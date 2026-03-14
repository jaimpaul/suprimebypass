#include "../../include/modifiers.hpp"

FragmentationModifier::FragmentationModifier(Mode mode, size_t fragment_size)
    : m_mode(mode)
    , m_fragment_size(fragment_size) {
}

const char* FragmentationModifier::description() const {
    switch (m_mode) {
        case Mode::IP_FRAGMENTATION:
            return "IP fragmentation - разбивает IP пакеты на мелкие фрагменты";
        case Mode::TCP_SEGMENTATION:
            return "TCP segmentation - разбивает TCP сегменты на части";
        case Mode::TLS_RECORD_SPLIT:
            return "TLS record split - разбивает TLS записи";
        default:
            return "Unknown fragmentation mode";
    }
}

ModificationResult FragmentationModifier::modify(PacketPtr packet) {
    auto start = std::chrono::steady_clock::now();
    ModificationResult result;
    result.success = false;
    
    switch (m_mode) {
        case Mode::IP_FRAGMENTATION:
            result = fragment_ip(packet);
            break;
        case Mode::TCP_SEGMENTATION:
            result = segment_tcp(packet);
            break;
        case Mode::TLS_RECORD_SPLIT:
            result = split_tls(packet);
            break;
    }
    
    auto end = std::chrono::steady_clock::now();
    result.processing_time_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
        end - start).count();
    
    m_stats.packets_processed++;
    if (result.success) {
        m_stats.packets_modified++;
    }
    
    return result;
}

ModificationResult FragmentationModifier::fragment_ip(PacketPtr packet) {
    ModificationResult result;
    result.success = false;
    
    std::vector<PacketPtr> fragments;
    if (packet->fragment(m_fragment_size, fragments)) {
        result.packets = fragments;
        result.success = true;
        result.description = "IP фрагментация на " + std::to_string(fragments.size()) + " частей";
    }
    
    return result;
}

ModificationResult FragmentationModifier::segment_tcp(PacketPtr packet) {
    ModificationResult result;
    result.success = false;
    
    if (!packet->is_tcp() || packet->payload_length() == 0) {
        return result;
    }
    
    size_t data_len = packet->payload_length();
    size_t segment_size = m_fragment_size;
    
    if (data_len <= segment_size) {
        return result;
    }
    
    // Создаем сегменты
    uint8_t* data = packet->payload();
    uint32_t seq = ntohl(packet->tcp_header()->seq_num);
    
    for (size_t offset = 0; offset < data_len; offset += segment_size) {
        size_t this_len = std::min(segment_size, data_len - offset);
        
        // Создаем новый пакет для сегмента
        std::vector<uint8_t> new_packet_data(
            packet->raw_data(), 
            packet->raw_data() + (data - packet->raw_data())
        );
        
        // Добавляем данные сегмента
        new_packet_data.insert(new_packet_data.end(), 
                              data + offset, data + offset + this_len);
        
        auto segment = std::make_shared<Packet>(new_packet_data.data(), 
                                                new_packet_data.size());
        
        // Обновляем TCP заголовок
        tcp_header* tcp = segment->tcp_header();
        tcp->seq_num = htonl(seq + offset);
        
        // Если это не последний сегмент, устанавливаем PSH флаг?
        if (offset + this_len < data_len) {
            // Может быть, установить какие-то флаги
        }
        
        // Пересчитываем checksum
        segment->update_checksums();
        
        result.packets.push_back(segment);
    }
    
    result.success = true;
    result.description = "TCP сегментация на " + std::to_string(result.packets.size()) + " частей";
    
    return result;
}

ModificationResult FragmentationModifier::split_tls(PacketPtr packet) {
    ModificationResult result;
    result.success = false;
    
    if (!packet->is_tls()) {
        return result;
    }
    
    // Реализация разбиения TLS записей
    // ...
    
    return result;
}

### 14. `src/engine/src/modifiers/ttl_changer.cpp` - TTL модификация

TTLModifier::TTLModifier(Strategy strategy, uint8_t value)
    : m_strategy(strategy)
    , m_value(value)
    , last_ttl(0) {
}

const char* TTLModifier::description() const {
    switch (m_strategy) {
        case Strategy::SET_FIXED:
            return "Устанавливает фиксированное значение TTL";
        case Strategy::DECREMENT:
            return "Уменьшает TTL на заданное значение";
        case Strategy::RANDOMIZE:
            return "Устанавливает случайное значение TTL";
        case Strategy::AUTO:
            return "Автоматически подбирает TTL для обхода DPI";
        default:
            return "Unknown TTL strategy";
    }
}

ModificationResult TTLModifier::modify(PacketPtr packet) {
    auto start = std::chrono::steady_clock::now();
    ModificationResult result;
    result.success = false;
    
    if (!packet->is_ipv4()) {
        return result;
    }
    
    uint8_t original_ttl = packet->ip_header()->ttl;
    uint8_t new_ttl = original_ttl;
    
    switch (m_strategy) {
        case Strategy::SET_FIXED:
            new_ttl = m_value;
            break;
            
        case Strategy::DECREMENT:
            new_ttl = original_ttl - std::min(m_value, original_ttl);
            break;
            
        case Strategy::RANDOMIZE:
            new_ttl = m_rng() % 255;
            break;
            
        case Strategy::AUTO:
            // Автоматический подбор
            if (last_ttl == 0) {
                last_ttl = original_ttl;
                new_ttl = 1;  // Начинаем с малого
            } else {
                last_ttl = last_ttl * 2 + 1;
                new_ttl = last_ttl % 255;
            }
            break;
    }
    
    packet->set_ttl(new_ttl);
    packet->update_checksums();
    
    result.success = true;
    result.description = "TTL изменен с " + std::to_string(original_ttl) + 
                         " на " + std::to_string(new_ttl);
    result.packets.push_back(packet);
    
    auto end = std::chrono::steady_clock::now();
    result.processing_time_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
        end - start).count();
    
    m_stats.packets_processed++;
    m_stats.packets_modified++;
    
    return result;
}