#include "../../include/modifiers.hpp"
#include <algorithm>
#include <cmath>

TTLModifier::TTLModifier(Mode mode, Scope scope, uint8_t value)
    : m_mode(mode)
    , m_scope(scope)
    , m_value(value)
    , m_min_ttl(1)
    , m_max_ttl(255)
    , m_preserve_original(false) {
    
    m_auto_state.current_ttl = 64;
    m_auto_state.successes = 0;
    m_auto_state.failures = 0;
    m_auto_state.last_adjust = std::chrono::steady_clock::now();
}

const char* TTLModifier::description() const {
    switch (m_mode) {
        case Mode::SET_FIXED:
            return "Устанавливает фиксированное значение TTL для обхода DPI, "
                   "которые проверяют целостность TTL";
        case Mode::DECREMENT:
            return "Уменьшает TTL на заданное значение, имитируя прохождение "
                   "через дополнительные маршрутизаторы";
        case Mode::INCREMENT:
            return "Увеличивает TTL для маскировки под пакеты, прошедшие "
                   "меньшее количество узлов";
        case Mode::RANDOMIZE:
            return "Устанавливает случайное значение TTL, чтобы DPI не мог "
                   "выработать стабильные сигнатуры";
        case Mode::AUTO:
            return "Автоматически подбирает оптимальное значение TTL на основе "
                   "анализа ответов от целевых серверов";
        case Mode::INCREMENTAL:
            return "Постепенно увеличивает TTL для каждого последующего пакета, "
                   "создавая уникальные паттерны";
        case Mode::DECREMENTAL:
            return "Постепенно уменьшает TTL, создавая нисходящий паттерн";
        default:
            return "TTL модификатор";
    }
}

bool TTLModifier::set_parameter(const std::string& name, const std::string& value) {
    if (name == "mode") {
        if (value == "fixed") m_mode = Mode::SET_FIXED;
        else if (value == "decrement") m_mode = Mode::DECREMENT;
        else if (value == "increment") m_mode = Mode::INCREMENT;
        else if (value == "random") m_mode = Mode::RANDOMIZE;
        else if (value == "auto") m_mode = Mode::AUTO;
        else if (value == "incremental") m_mode = Mode::INCREMENTAL;
        else if (value == "decremental") m_mode = Mode::DECREMENTAL;
        else return false;
        return true;
    }
    else if (name == "scope") {
        if (value == "all") m_scope = Scope::ALL_PACKETS;
        else if (value == "first") m_scope = Scope::FIRST_PACKET_ONLY;
        else if (value == "syn") m_scope = Scope::SYN_ONLY;
        else if (value == "data") m_scope = Scope::DATA_ONLY;
        else if (value == "per_connection") m_scope = Scope::PER_CONNECTION;
        else return false;
        return true;
    }
    else if (name == "value") {
        m_value = static_cast<uint8_t>(std::stoi(value));
        return true;
    }
    else if (name == "min_ttl") {
        m_min_ttl = static_cast<uint8_t>(std::stoi(value));
        return true;
    }
    else if (name == "max_ttl") {
        m_max_ttl = static_cast<uint8_t>(std::stoi(value));
        return true;
    }
    else if (name == "preserve_original") {
        m_preserve_original = (value == "true" || value == "1");
        return true;
    }
    return false;
}

std::map<std::string, std::string> TTLModifier::get_parameters() const {
    std::map<std::string, std::string> params;
    
    const char* mode_str = "";
    switch (m_mode) {
        case Mode::SET_FIXED: mode_str = "fixed"; break;
        case Mode::DECREMENT: mode_str = "decrement"; break;
        case Mode::INCREMENT: mode_str = "increment"; break;
        case Mode::RANDOMIZE: mode_str = "random"; break;
        case Mode::AUTO: mode_str = "auto"; break;
        case Mode::INCREMENTAL: mode_str = "incremental"; break;
        case Mode::DECREMENTAL: mode_str = "decremental"; break;
    }
    params["mode"] = mode_str;
    
    const char* scope_str = "";
    switch (m_scope) {
        case Scope::ALL_PACKETS: scope_str = "all"; break;
        case Scope::FIRST_PACKET_ONLY: scope_str = "first"; break;
        case Scope::SYN_ONLY: scope_str = "syn"; break;
        case Scope::DATA_ONLY: scope_str = "data"; break;
        case Scope::PER_CONNECTION: scope_str = "per_connection"; break;
    }
    params["scope"] = scope_str;
    
    params["value"] = std::to_string(m_value);
    params["min_ttl"] = std::to_string(m_min_ttl);
    params["max_ttl"] = std::to_string(m_max_ttl);
    params["preserve_original"] = m_preserve_original ? "true" : "false";
    
    return params;
}

bool TTLModifier::should_modify(PacketPtr packet) const {
    if (!packet->is_ipv4()) return false;
    
    switch (m_scope) {
        case Scope::ALL_PACKETS:
            return true;
            
        case Scope::FIRST_PACKET_ONLY: {
            uint64_t conn_id = packet->connection_id();
            auto it = m_connection_ttls.find(conn_id);
            return (it == m_connection_ttls.end());
        }
            
        case Scope::SYN_ONLY:
            return packet->is_tcp() && packet->tcp_header()->syn();
            
        case Scope::DATA_ONLY:
            return packet->is_tcp() && packet->payload_length() > 0;
            
        case Scope::PER_CONNECTION:
            return true; // Обрабатывается отдельно
            
        default:
            return false;
    }
}

uint8_t TTLModifier::calculate_ttl(PacketPtr packet, uint8_t original) {
    uint8_t new_ttl = original;
    
    switch (m_mode) {
        case Mode::SET_FIXED:
            new_ttl = m_value;
            break;
            
        case Mode::DECREMENT:
            new_ttl = (original > m_value) ? (original - m_value) : 1;
            break;
            
        case Mode::INCREMENT:
            new_ttl = std::min(original + m_value, 255);
            break;
            
        case Mode::RANDOMIZE:
            new_ttl = m_min_ttl + (m_rng() % (m_max_ttl - m_min_ttl + 1));
            break;
            
        case Mode::AUTO:
            new_ttl = auto_adjust_ttl(original);
            break;
            
        case Mode::INCREMENTAL: {
            uint64_t conn_id = packet->connection_id();
            auto& state = m_connection_ttls[conn_id];
            if (state.packets_seen == 0) {
                state.ttl = m_min_ttl;
            } else {
                state.ttl = std::min(state.ttl + 1, m_max_ttl);
            }
            state.packets_seen++;
            new_ttl = state.ttl;
            break;
        }
            
        case Mode::DECREMENTAL: {
            uint64_t conn_id = packet->connection_id();
            auto& state = m_connection_ttls[conn_id];
            if (state.packets_seen == 0) {
                state.ttl = m_max_ttl;
            } else {
                state.ttl = (state.ttl > m_min_ttl) ? (state.ttl - 1) : m_min_ttl;
            }
            state.packets_seen++;
            new_ttl = state.ttl;
            break;
        }
    }
    
    return new_ttl;
}

uint8_t TTLModifier::auto_adjust_ttl(uint8_t original) {
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        now - m_auto_state.last_adjust).count();
    
    if (elapsed > 1000) { // Каждую секунду корректируем
        float success_rate = (m_auto_state.successes + m_auto_state.failures) > 0 ?
            static_cast<float>(m_auto_state.successes) / 
            (m_auto_state.successes + m_auto_state.failures) : 0.5f;
        
        if (success_rate < 0.7f) {
            // Низкая успешность - пробуем другое значение
            m_auto_state.current_ttl = m_min_ttl + (m_rng() % (m_max_ttl - m_min_ttl + 1));
        } else if (success_rate > 0.95f) {
            // Очень высокая успешность - можно попробовать оптимизировать
            m_auto_state.current_ttl = std::min(
                static_cast<int>(m_auto_state.current_ttl + 1),
                static_cast<int>(m_max_ttl)
            );
        }
        
        m_auto_state.successes = 0;
        m_auto_state.failures = 0;
        m_auto_state.last_adjust = now;
    }
    
    return m_auto_state.current_ttl;
}

ModificationResult TTLModifier::modify(PacketPtr packet) {
    auto start_time = std::chrono::high_resolution_clock::now();
    ModificationResult result;
    
    if (!should_modify(packet)) {
        result.packets.push_back(packet);
        result.success = false;
        return result;
    }
    
    uint8_t original_ttl = packet->ip_header()->ttl;
    uint8_t new_ttl = calculate_ttl(packet, original_ttl);
    
    if (m_preserve_original && new_ttl == original_ttl) {
        result.packets.push_back(packet);
        result.success = false;
        return result;
    }
    
    // Создаем модифицированную копию пакета
    std::vector<uint8_t> packet_data(
        packet->raw_data(),
        packet->raw_data() + packet->raw_length()
    );
    
    auto modified_packet = std::make_shared<Packet>(
        packet_data.data(), packet_data.size()
    );
    
    modified_packet->set_ttl(new_ttl);
    modified_packet->update_checksums();
    
    result.packets.push_back(modified_packet);
    result.success = true;
    result.description = "TTL изменен с " + std::to_string(original_ttl) + 
                         " на " + std::to_string(new_ttl);
    
    // Обновляем статистику
    m_stats.packets_processed++;
    m_stats.packets_modified++;
    
    auto end_time = std::chrono::high_resolution_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(
        end_time - start_time).count();
    m_stats.update(elapsed);
    result.processing_time_ns = elapsed;
    
    return result;
}