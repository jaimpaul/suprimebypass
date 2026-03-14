#include "../../include/strategies.hpp"

class StrategyALT3 : public Strategy {
private:
    struct FakeStrategyConfig {
        size_t fake_size = 32;
        int fake_count = 2;
        bool multidisorder = true;
        bool apply_to_http = true;
        bool apply_to_tls = true;
        bool apply_to_quic = true;
        std::vector<std::string> target_domains;
    };

    FakeStrategyConfig config;
    std::unique_ptr<FakeSegmentModifier> fake_modifier;
    std::map<uint64_t, int> connection_fake_count;

    bool should_process_packet(PacketPtr packet) {
        if (!packet->is_tcp()) return false;

        // Проверяем по портам
        uint16_t dport = packet->dst_port();
        if (dport != 80 && dport != 443 && dport != 8080 && dport != 8443) {
            return false;
        }

        // Проверяем по протоколу
        if (packet->is_http() && !config.apply_to_http) return false;
        if (packet->is_tls() && !config.apply_to_tls) return false;
        
        // Здесь можно добавить проверку по доменам
        // ...

        return true;
    }

public:
    StrategyALT3() {
        fake_modifier = std::make_unique<FakeSegmentModifier>(
            FakeSegmentModifier::FakeType::MULTI_DISORDER,
            config.fake_size,
            config.fake_count
        );
    }

    const char* name() const override {
        return "ALT3 - Fake Segments";
    }

    const char* description() const override {
        return "Стратегия с фейковыми сегментами. Добавляет искусственные пакеты "
               "для сбивания DPI. Эффективна против Ростелекома и Дом.ru.";
    }

    bool set_parameter(const std::string& name, const std::string& value) override {
        if (name == "fake_size") {
            config.fake_size = std::stoul(value);
            return true;
        } else if (name == "fake_count") {
            config.fake_count = std::stoul(value);
            return true;
        } else if (name == "multidisorder") {
            config.multidisorder = (value == "true");
            return true;
        } else if (name == "apply_to_http") {
            config.apply_to_http = (value == "true");
            return true;
        } else if (name == "apply_to_tls") {
            config.apply_to_tls = (value == "true");
            return true;
        }
        return false;
    }

    std::map<std::string, std::string> get_parameters() const override {
        return {
            {"fake_size", std::to_string(config.fake_size)},
            {"fake_count", std::to_string(config.fake_count)},
            {"multidisorder", config.multidisorder ? "true" : "false"},
            {"apply_to_http", config.apply_to_http ? "true" : "false"},
            {"apply_to_tls", config.apply_to_tls ? "true" : "false"}
        };
    }

    ProcessingResult process_packet(PacketPtr packet) override {
        start_timer();
        ProcessingResult result;
        
        m_stats.total_packets++;

        if (!should_process_packet(packet)) {
            result.packets.push_back(packet);
            return result;
        }

        uint64_t conn_id = packet->connection_id();
        int& fake_count = connection_fake_count[conn_id];

        // Решаем, добавлять ли фейки для этого пакета
        bool add_fakes = false;
        
        if (fake_count < 3) { // Для новых соединений добавляем больше фейков
            add_fakes = true;
            fake_count++;
        } else {
            // Для установленных соединений добавляем фейки с вероятностью 30%
            add_fakes = (rand() % 100 < 30);
        }

        if (add_fakes) {
            // Обновляем конфиг модификатора
            fake_modifier = std::make_unique<FakeSegmentModifier>(
                config.multidisorder ? 
                    FakeSegmentModifier::FakeType::MULTI_DISORDER :
                    FakeSegmentModifier::FakeType::INTERLEAVED,
                config.fake_size,
                config.fake_count
            );

            auto mod_result = fake_modifier->modify(packet);
            
            if (mod_result.success) {
                result.packets = mod_result.packets;
                result.modified = true;
                result.description = mod_result.description;
                
                m_stats.modified_packets++;
                m_stats.fragmented_packets += mod_result.packets.size() - 1;
                m_stats.custom_stats["fakes_added"] += config.fake_count;
            } else {
                result.packets.push_back(packet);
            }
        } else {
            result.packets.push_back(packet);
        }

        // Очищаем старые соединения
        if (connection_fake_count.size() > 10000) {
            connection_fake_count.clear();
        }

        result.processing_time_ns = stop_timer();
        m_stats.total_processing_time_ns += result.processing_time_ns;

        return result;
    }

    bool is_compatible_with(const std::string& provider) const override {
        return provider.find("Ростелеком") != std::string::npos ||
               provider.find("Дом.ru") != std::string::npos ||
               provider.find("Dom.ru") != std::string::npos;
    }
};