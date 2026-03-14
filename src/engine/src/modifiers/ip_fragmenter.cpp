#include "../../include/modifiers.hpp"
#include <cstring>

class IPFragmenter {
private:
    struct IPHeader {
        uint8_t version_ihl;
        uint8_t tos;
        uint16_t total_len;
        uint16_t id;
        uint16_t flags_frag;
        uint8_t ttl;
        uint8_t protocol;
        uint16_t checksum;
        uint32_t src;
        uint32_t dst;
    };

    static uint16_t calculate_checksum(const uint8_t* data, size_t len) {
        uint32_t sum = 0;
        for (size_t i = 0; i < len; i += 2) {
            uint16_t word = (i + 1 < len) ? 
                (data[i] << 8) | data[i + 1] : 
                (data[i] << 8);
            sum += word;
            while (sum >> 16) sum = (sum & 0xFFFF) + (sum >> 16);
        }
        return ~sum;
    }

public:
    static std::vector<PacketPtr> fragment_ip_packet(PacketPtr packet, size_t mtu) {
        std::vector<PacketPtr> result;

        if (!packet->is_ipv4()) {
            result.push_back(packet);
            return result;
        }

        const uint8_t* ip_header_start = packet->raw_data();
        size_t ip_header_len = packet->ip_header()->header_length();
        const uint8_t* payload_start = ip_header_start + ip_header_len;
        size_t payload_len = packet->payload_length();

        // Проверяем, нужна ли фрагментация
        size_t max_payload_per_frag = ((mtu - ip_header_len) / 8) * 8; // Должно быть кратно 8
        
        if (payload_len <= max_payload_per_frag) {
            result.push_back(packet);
            return result;
        }

        // Получаем оригинальные значения
        IPHeader* orig_ip = (IPHeader*)ip_header_start;
        uint16_t ip_id = orig_ip->id;
        uint8_t tos = orig_ip->tos;
        uint8_t ttl = orig_ip->ttl;
        uint8_t protocol = orig_ip->protocol;
        uint32_t src = orig_ip->src;
        uint32_t dst = orig_ip->dst;

        // Создаем фрагменты
        size_t offset = 0;
        uint16_t frag_offset = 0;
        int frag_count = 0;

        while (offset < payload_len) {
            size_t frag_payload_len = std::min(max_payload_per_frag, payload_len - offset);
            bool more_frags = (offset + frag_payload_len < payload_len);

            // Создаем фрагмент
            size_t frag_total_len = ip_header_len + frag_payload_len;
            std::vector<uint8_t> frag_data(frag_total_len);

            // Копируем IP заголовок
            memcpy(frag_data.data(), ip_header_start, ip_header_len);
            
            // Копируем данные фрагмента
            memcpy(frag_data.data() + ip_header_len,
                   payload_start + offset, frag_payload_len);

            // Модифицируем IP заголовок фрагмента
            IPHeader* frag_ip = (IPHeader*)frag_data.data();
            frag_ip->total_len = htons(frag_total_len);
            frag_ip->id = ip_id;
            
            // Устанавливаем флаги фрагментации
            uint16_t flags_frag = (frag_offset / 8); // Смещение в 8-байтовых блоках
            if (more_frags) {
                flags_frag |= 0x2000; // MF bit
            }
            frag_ip->flags_frag = htons(flags_frag);
            
            // Пересчитываем checksum
            frag_ip->checksum = 0;
            frag_ip->checksum = calculate_checksum(frag_data.data(), ip_header_len);

            // Создаем пакет
            auto frag_packet = std::make_shared<Packet>(
                frag_data.data(), frag_data.size()
            );
            result.push_back(frag_packet);

            offset += frag_payload_len;
            frag_offset += frag_payload_len;
            frag_count++;
        }

        return result;
    }
};

// В классе FragmentationModifier добавляем реальную реализацию IP фрагментации
ModificationResult FragmentationModifier::fragment_ip(PacketPtr packet) {
    ModificationResult result;
    result.success = true;
    
    auto fragments = IPFragmenter::fragment_ip_packet(packet, m_fragment_size);
    result.packets = fragments;
    
    result.description = "IP фрагментирован на " + std::to_string(fragments.size()) + " частей";
    
    return result;
}