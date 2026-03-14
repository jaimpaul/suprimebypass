#include "../../include/strategies.hpp"

StrategyALT2::StrategyALT2()
    : m_ttl_strategy(TTLModifier::Strategy::SET_FIXED)
    , m_ttl_value(3)
    , m_apply_to_all(true)
    , m_packets_with_low_ttl(0) {
    
    m_target_ports = {80, 443, 8080, 8443};
    m_ttl_modifier = std::make_unique<TTLModifier>(m_ttl_strategy, m_ttl_value);
}

const char* StrategyALT2::description() const {
    return "ALT2: TTL модификация - изменяет Time To Live в IP заголовках. "
           "Эффективна против DPI, которые анализируют TTL для обнаружения обхода.";
}

bool StrategyALT2::set_parameter(const std::string& name, const std::string& value) {
    if (name == "ttl_strategy") {
        if (value == "fixed") m_ttl_strategy = TTLModifier::Strategy::SET_FIXED;
        else if (value == "decrement") m_ttl_strategy = TTLModifier::Strategy::DECREMENT;
        else if (value == "random") m_ttl_strategy = TTLModifier::Strategy::RANDOMIZE;
        else if (value == "auto") m_ttl_strategy = TTLModifier::Strategy::AUTO;
        return true;
    } else if (name == "ttl_value") {
        m_ttl_value = std::stoul(value);
        return true;
    } else if (name == "apply_to_all") {
        m_apply_to_all = (value == "true" || value == "1");
        return true;
    } else if (name == "add_port") {
        m_target_ports.push_back(std::stoul(value));
        return true;
    }
    return false;
}

std::map<std::string, std::string> StrategyALT2::get_parameters() const {
    std::string strategy_str;
    switch (m_ttl_strategy) {
        case TTLModifier::Strategy::SET_FIXED: strategy_str = "fixed"; break;
        case TTLModifier::Strategy::DECREMENT: strategy_str = "decrement"; break;
        case TTLModifier::Strategy::RANDOMIZE: strategy_str = "random"; break;
        case TTLModifier::Strategy::AUTO: strategy_str = "auto"; break;
    }
    
    return {
        {"ttl_strategy", strategy_str},
        {"ttl_value", std::to_string(m_ttl_value)},
        {"apply_to_all", m_apply_to_all ? "true" : "false"}
    };
}

ProcessingResult StrategyALT2::process_packet(PacketPtr packet) {
    start_timer();
    ProcessingResult result;
    result.modified = false;
    
    if (!packet->is_ipv4()) {
        m_stats.total_packets++;
        return result;
    }
    
    // Проверяем, нужно ли обрабатывать этот пакет
    bool should_process = m_apply_to_all;
    
    if (!should_process && packet->is_tcp()) {
        uint16_t port = packet->dst_port();
        for (auto p : m_target_ports) {
            if (port == p) {
                should_process = true;
                break;
            }
        }
    }
    
    if (should_process) {
        auto mod_result = m_ttl_modifier->modify(packet);
        
        if (mod_result.success) {
            result.modified = true;
            result.packets = mod_result.packets;
            
            if (packet->ip_header()->ttl < 10) {
                m_packets_with_low_ttl++;
            }
        }
    }
    
    if (!result.modified) {
        result.packets.push_back(packet);
    }
    
    m_stats.total_packets++;
    if (result.modified) {
        m_stats.modified_packets++;
    }
    
    result.processing_time_ns = stop_timer();
    m_stats.total_processing_time_ns += result.processing_time_ns;
    
    return result;
}

bool StrategyALT2::is_compatible_with(const std::string& provider) const {
    // ALT2 особенно хорош для Tele2 и Дом.ru
    return provider.find("Tele2") != std::string::npos ||
           provider.find("Дом.ru") != std::string::npos ||
           provider.find("Dom.ru") != std::string::npos;
}