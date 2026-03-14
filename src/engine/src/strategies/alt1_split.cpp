#include "../../include/strategies.hpp"

StrategyALT1::StrategyALT1()
    : m_fragment_size(40)
    , m_modify_host_case(true)
    , m_split_first_packet_only(true) {
    
    m_fragmenter = std::make_unique<FragmentationModifier>(
        FragmentationModifier::Mode::TCP_SEGMENTATION, m_fragment_size
    );
    
    m_case_modifier = std::make_unique<HeaderCaseModifier>(
        HeaderCaseModifier::CaseMode::TO_LOWER
    );
    
    m_target_domains = {
        "discord.com", "youtube.com", "google.com", 
        "instagram.com", "facebook.com", "twitter.com"
    };
}

const char* StrategyALT1::description() const {
    return "ALT1: Фрагментация TCP сегментов + изменение регистра Host: заголовка. "
           "Базовая стратегия, работает на большинстве провайдеров.";
}

bool StrategyALT1::set_parameter(const std::string& name, const std::string& value) {
    if (name == "fragment_size") {
        m_fragment_size = std::stoul(value);
        return true;
    } else if (name == "modify_host_case") {
        m_modify_host_case = (value == "true" || value == "1");
        return true;
    } else if (name == "split_first_only") {
        m_split_first_packet_only = (value == "true" || value == "1");
        return true;
    } else if (name == "add_domain") {
        m_target_domains.push_back(value);
        return true;
    }
    return false;
}

std::map<std::string, std::string> StrategyALT1::get_parameters() const {
    return {
        {"fragment_size", std::to_string(m_fragment_size)},
        {"modify_host_case", m_modify_host_case ? "true" : "false"},
        {"split_first_only", m_split_first_packet_only ? "true" : "false"}
    };
}

bool StrategyALT1::is_target_domain(const std::string& host) {
    for (const auto& domain : m_target_domains) {
        if (host.find(domain) != std::string::npos) {
            return true;
        }
    }
    return false;
}

ProcessingResult StrategyALT1::process_packet(PacketPtr packet) {
    start_timer();
    ProcessingResult result;
    result.modified = false;
    
    if (!packet->is_tcp() || !packet->is_http()) {
        m_stats.total_packets++;
        return result;
    }
    
    uint64_t conn_id = packet->connection_id();
    bool is_first = (m_connections.find(conn_id) == m_connections.end());
    
    // Проверяем целевой домен
    std::string host;
    // Здесь должен быть код извлечения Host из HTTP
    // ...
    
    bool should_process = is_target_domain(host);
    
    std::vector<PacketPtr> processed_packets;
    processed_packets.push_back(packet);
    
    // Применяем модификации
    if (should_process) {
        // Изменение регистра Host:
        if (m_modify_host_case) {
            auto mod_result = m_case_modifier->modify(packet);
            if (mod_result.success) {
                result.modified = true;
                m_stats.custom_stats["host_modified"]++;
            }
        }
        
        // Фрагментация первого пакета
        if ((!m_split_first_packet_only || is_first) && packet->payload_length() > 0) {
            auto frag_result = m_fragmenter->modify(packet);
            if (frag_result.success && !frag_result.packets.empty()) {
                processed_packets = frag_result.packets;
                result.modified = true;
                m_stats.fragmented_packets += frag_result.packets.size() - 1;
                m_stats.custom_stats["fragmented"]++;
            }
        }
    }
    
    // Обновляем состояние соединения
    if (is_first) {
        ConnectionState state;
        state.first_packet_processed = true;
        state.first_packet_time = std::chrono::steady_clock::now();
        m_connections[conn_id] = state;
    }
    
    result.packets = processed_packets;
    
    m_stats.total_packets++;
    if (result.modified) {
        m_stats.modified_packets++;
    }
    
    result.processing_time_ns = stop_timer();
    m_stats.total_processing_time_ns += result.processing_time_ns;
    
    return result;
}

bool StrategyALT1::is_compatible_with(const std::string& provider) const {
    // ALT1 работает на всех провайдерах, но особенно хорош для МТС и Мегафон
    return true;
}