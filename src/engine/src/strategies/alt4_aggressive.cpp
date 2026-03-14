#include "../../include/strategies.hpp"
#include <queue>
#include <mutex>

class StrategyALT4 : public Strategy {
private:
    struct AggressiveConfig {
        bool use_fragmentation = true;
        bool use_ttl = true;
        bool use_fake = true;
        bool use_case_mod = true;
        size_t fragment_size = 32;
        uint8_t ttl_value = 2;
        int fake_count = 3;
        size_t fake_size = 24;
        bool randomize_order = true;
        bool apply_to_all = false;
        std::vector<uint16_t> target_ports = {80, 443, 8080, 8443};
    };

    AggressiveConfig config;
    
    // Модификаторы
    std::unique_ptr<FragmentationModifier> fragmenter;
    std::unique_ptr<TTLModifier> ttl_modifier;
    std::unique_ptr<FakeSegmentModifier> fake_modifier;
    std::unique_ptr<HeaderCaseModifier> case_modifier;
    std::unique_ptr<CompositeModifier> composite;

    // Состояние соединений
    struct ConnectionState {
        int packet_count;
        bool syn_seen;
        bool handshake_done;
        std::chrono::steady_clock::time_point last_packet;
        std::vector<uint32_t> seq_numbers;
    };
    
    std::map<uint64_t, ConnectionState> connections;
    std::mutex connections_mutex;

    bool is_target_port(uint16_t port) {
        if (config.apply_to_all) return true;
        for (auto p : config.target_ports) {
            if (port == p) return true;
        }
        return false;
    }

    ConnectionState& get_connection_state(uint64_t conn_id) {
        std::lock_guard<std::mutex> lock(connections_mutex);
        auto it = connections.find(conn_id);
        if (it == connections.end()) {
            ConnectionState state;
            state.packet_count = 0;
            state.syn_seen = false;
            state.handshake_done = false;
            state.last_packet = std::chrono::steady_clock::now();
            connections[conn_id] = state;
            return connections[conn_id];
        }
        return it->second;
    }

    void cleanup_old_connections() {
        auto now = std::chrono::steady_clock::now();
        std::lock_guard<std::mutex> lock(connections_mutex);
        
        auto it = connections.begin();
        while (it != connections.end()) {
            auto age = std::chrono::duration_cast<std::chrono::seconds>(
                now - it->second.last_packet).count();
            if (age > 60) {  // Удаляем соединения старше 60 секунд
                it = connections.erase(it);
            } else {
                ++it;
            }
        }
    }

public:
    StrategyALT4() {
        // Инициализируем все модификаторы
        fragmenter = std::make_unique<FragmentationModifier>(
            FragmentationModifier::Mode::TCP_SEGMENTATION, 
            config.fragment_size
        );
        
        ttl_modifier = std::make_unique<TTLModifier>(
            TTLModifier::Strategy::SET_FIXED, 
            config.ttl_value
        );
        
        fake_modifier = std::make_unique<FakeSegmentModifier>(
            FakeSegmentModifier::FakeType::MULTI_DISORDER,
            config.fake_size,
            config.fake_count
        );
        
        case_modifier = std::make_unique<HeaderCaseModifier>(
            HeaderCaseModifier::CaseMode::RANDOMIZE
        );
        
        // Создаем композитный модификатор
        composite = std::make_unique<CompositeModifier>();
    }

    const char* name() const override {
        return "ALT4 - Aggressive";
    }

    const char* description() const override {
        return "Агрессивная комбинированная стратегия. Применяет одновременно "
               "фрагментацию, TTL модификацию, фейковые сегменты и изменение регистра. "
               "Максимальная эффективность против любых DPI.";
    }

    bool initialize() override {
        // Настраиваем композитный модификатор
        if (config.use_fragmentation) {
            composite->add_modifier(std::move(fragmenter));
        }
        if (config.use_ttl) {
            composite->add_modifier(std::move(ttl_modifier));
        }
        if (config.use_fake) {
            composite->add_modifier(std::move(fake_modifier));
        }
        if (config.use_case_mod) {
            composite->add_modifier(std::move(case_modifier));
        }
        
        return true;
    }

    bool set_parameter(const std::string& name, const std::string& value) override {
        if (name == "use_fragmentation") {
            config.use_fragmentation = (value == "true");
        } else if (name == "use_ttl") {
            config.use_ttl = (value == "true");
        } else if (name == "use_fake") {
            config.use_fake = (value == "true");
        } else if (name == "use_case_mod") {
            config.use_case_mod = (value == "true");
        } else if (name == "fragment_size") {
            config.fragment_size = std::stoul(value);
        } else if (name == "ttl_value") {
            config.ttl_value = std::stoul(value);
        } else if (name == "fake_count") {
            config.fake_count = std::stoul(value);
        } else if (name == "fake_size") {
            config.fake_size = std::stoul(value);
        } else if (name == "randomize_order") {
            config.randomize_order = (value == "true");
        } else if (name == "apply_to_all") {
            config.apply_to_all = (value == "true");
        } else if (name == "add_port") {
            config.target_ports.push_back(std::stoul(value));
        }
        return true;
    }

    std::map<std::string, std::string> get_parameters() const override {
        std::string ports;
        for (size_t i = 0; i < config.target_ports.size(); i++) {
            if (i > 0) ports += ",";
            ports += std::to_string(config.target_ports[i]);
        }

        return {
            {"use_fragmentation", config.use_fragmentation ? "true" : "false"},
            {"use_ttl", config.use_ttl ? "true" : "false"},
            {"use_fake", config.use_fake ? "true" : "false"},
            {"use_case_mod", config.use_case_mod ? "true" : "false"},
            {"fragment_size", std::to_string(config.fragment_size)},
            {"ttl_value", std::to_string(config.ttl_value)},
            {"fake_count", std::to_string(config.fake_count)},
            {"fake_size", std::to_string(config.fake_size)},
            {"randomize_order", config.randomize_order ? "true" : "false"},
            {"apply_to_all", config.apply_to_all ? "true" : "false"},
            {"target_ports", ports}
        };
    }

    ProcessingResult process_packet(PacketPtr packet) override {
        start_timer();
        ProcessingResult result;

        if (!packet->is_ipv4() || !packet->is_tcp()) {
            result.packets.push_back(packet);
            m_stats.total_packets++;
            return result;
        }

        // Проверяем порт
        if (!is_target_port(packet->dst_port()) && !config.apply_to_all) {
            result.packets.push_back(packet);
            m_stats.total_packets++;
            return result;
        }

        uint64_t conn_id = packet->connection_id();
        auto& state = get_connection_state(conn_id);
        state.packet_count++;
        state.last_packet = std::chrono::steady_clock::now();

        // Определяем фазу соединения
        bool is_syn = packet->tcp_header()->syn();
        bool is_ack = packet->tcp_header()->ack();
        
        if (is_syn && !is_ack) {
            state.syn_seen = true;
        }

        // Адаптируем агрессивность в зависимости от фазы
        bool aggressive_mode = false;
        
        if (state.packet_count < 5) {
            // Начало соединения - максимальная агрессия
            aggressive_mode = true;
        } else if (state.packet_count < 20) {
            // Установка соединения - средняя агрессия
            aggressive_mode = (state.packet_count % 2 == 0);
        } else {
            // Установленное соединение - минимальная агрессия
            aggressive_mode = (rand() % 100 < 20);
        }

        // Применяем модификации
        std::vector<PacketPtr> current_packets = {packet};

        if (aggressive_mode) {
            // Применяем все модификаторы
            for (auto& pkt : current_packets) {
                auto mod_result = composite->modify(pkt);
                if (mod_result.success) {
                    result.modified = true;
                    // Объединяем результаты
                    std::vector<PacketPtr> new_packets;
                    for (auto& modified_pkt : mod_result.packets) {
                        new_packets.push_back(modified_pkt);
                    }
                    current_packets = std::move(new_packets);
                }
            }
        } else {
            // Режим пониженной агрессии - только TTL и регистр
            if (config.use_ttl) {
                auto mod_result = ttl_modifier->modify(packet);
                if (mod_result.success) {
                    result.modified = true;
                }
            }
            if (config.use_case_mod && packet->is_http()) {
                auto mod_result = case_modifier->modify(packet);
                if (mod_result.success) {
                    result.modified = true;
                }
            }
            current_packets = {packet};
        }

        // Если нужно, рандомизируем порядок пакетов
        if (config.randomize_order && current_packets.size() > 1) {
            std::shuffle(current_packets.begin(), current_packets.end(),
                        std::mt19937(std::random_device{}()));
        }

        result.packets = std::move(current_packets);

        // Обновляем статистику
        m_stats.total_packets++;
        if (result.modified) {
            m_stats.modified_packets++;
            m_stats.custom_stats["aggressive_applications"]++;
        }

        // Периодическая очистка старых соединений
        if (m_stats.total_packets % 1000 == 0) {
            cleanup_old_connections();
        }

        result.processing_time_ns = stop_timer();
        m_stats.total_processing_time_ns += result.processing_time_ns;

        return result;
    }

    bool is_compatible_with(const std::string& provider) const override {
        // ALT4 работает с любым провайдером, но особенно хорош для Билайна
        return provider.find("Билайн") != std::string::npos || true;
    }

    StrategyType type() const override {
        return StrategyType::ALT4_AGGRESSIVE;
    }
};