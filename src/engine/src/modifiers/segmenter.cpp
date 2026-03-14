#include "../../include/modifiers.hpp"
#include <cstring>
#include <algorithm>

class TCPSegmenter {
private:
    struct TCPHeader {
        uint16_t src_port;
        uint16_t dst_port;
        uint32_t seq_num;
        uint32_t ack_num;
        uint16_t data_offset_flags;
        uint16_t window;
        uint16_t checksum;
        uint16_t urgent_ptr;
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

    static uint16_t pseudo_header_checksum(uint32_t src_ip, uint32_t dst_ip,
                                           uint8_t protocol, uint16_t tcp_len,
                                           const uint8_t* tcp_data, size_t tcp_data_len) {
        struct PseudoHeader {
            uint32_t src;
            uint32_t dst;
            uint8_t zero;
            uint8_t proto;
            uint16_t len;
        } ph;

        ph.src = src_ip;
        ph.dst = dst_ip;
        ph.zero = 0;
        ph.proto = protocol;
        ph.len = htons(tcp_len + tcp_data_len);

        uint32_t sum = 0;
        uint16_t* ptr = (uint16_t*)&ph;
        for (int i = 0; i < sizeof(ph) / 2; i++) {
            sum += ptr[i];
            while (sum >> 16) sum = (sum & 0xFFFF) + (sum >> 16);
        }

        ptr = (uint16_t*)tcp_data;
        for (size_t i = 0; i < (tcp_len + tcp_data_len + 1) / 2; i++) {
            if (i * 2 < tcp_len + tcp_data_len) {
                uint16_t word;
                if (i * 2 + 1 < tcp_len + tcp_data_len) {
                    word = (tcp_data[i * 2] << 8) | tcp_data[i * 2 + 1];
                } else {
                    word = tcp_data[i * 2] << 8;
                }
                sum += word;
                while (sum >> 16) sum = (sum & 0xFFFF) + (sum >> 16);
            }
        }

        return ~sum;
    }

public:
    static std::vector<PacketPtr> segment_tcp_packet(PacketPtr packet, size_t max_seg_size) {
        std::vector<PacketPtr> result;

        if (!packet->is_tcp() || packet->payload_length() == 0) {
            result.push_back(packet);
            return result;
        }

        const uint8_t* ip_header_start = packet->raw_data();
        size_t ip_header_len = packet->ip_header()->header_length();
        const uint8_t* tcp_header_start = ip_header_start + ip_header_len;
        size_t tcp_header_len = packet->tcp_header()->data_offset() * 4;
        const uint8_t* payload_start = tcp_header_start + tcp_header_len;
        size_t payload_len = packet->payload_length();

        if (payload_len <= max_seg_size) {
            result.push_back(packet);
            return result;
        }

        // Получаем оригинальные значения
        uint32_t src_ip = packet->ip_header()->src_addr;
        uint32_t dst_ip = packet->ip_header()->dst_addr;
        uint16_t ip_id = packet->ip_header()->id;
        uint8_t ttl = packet->ip_header()->ttl;
        uint8_t tos = packet->ip_header()->tos;
        
        TCPHeader* orig_tcp = (TCPHeader*)tcp_header_start;
        uint32_t base_seq = ntohl(orig_tcp->seq_num);
        uint32_t ack_num = orig_tcp->ack_num;
        uint16_t window = orig_tcp->window;
        uint16_t flags = ntohs(orig_tcp->data_offset_flags);

        // Убираем флаги, которые должны быть только в последнем сегменте
        flags &= ~0x0100; // FIN
        flags &= ~0x0008; // PSH

        // Создаем сегменты
        size_t offset = 0;
        int seg_count = 0;

        while (offset < payload_len) {
            size_t seg_size = std::min(max_seg_size, payload_len - offset);
            bool last_seg = (offset + seg_size >= payload_len);

            // Создаем новый пакет
            size_t new_packet_len = ip_header_len + tcp_header_len + seg_size;
            std::vector<uint8_t> new_packet(new_packet_len);

            // Копируем IP заголовок
            memcpy(new_packet.data(), ip_header_start, ip_header_len);
            
            // Копируем TCP заголовок
            memcpy(new_packet.data() + ip_header_len, tcp_header_start, tcp_header_len);
            
            // Копируем данные сегмента
            memcpy(new_packet.data() + ip_header_len + tcp_header_len,
                   payload_start + offset, seg_size);

            // Модифицируем IP заголовок
            ipv4_header* new_ip = (ipv4_header*)new_packet.data();
            new_ip->total_length = htons(ip_header_len + tcp_header_len + seg_size);
            new_ip->id = htons(ntohs(ip_id) + seg_count);
            new_ip->checksum = 0;

            // Модифицируем TCP заголовок
            TCPHeader* new_tcp = (TCPHeader*)(new_packet.data() + ip_header_len);
            new_tcp->seq_num = htonl(base_seq + offset);
            new_tcp->ack_num = ack_num;
            new_tcp->window = window;

            // Устанавливаем флаги
            uint16_t new_flags = flags;
            if (last_seg) {
                new_flags |= (ntohs(orig_tcp->data_offset_flags) & (0x0100 | 0x0008)); // FIN | PSH
            }
            new_tcp->data_offset_flags = htons(new_flags);

            // Рассчитываем checksum TCP
            new_tcp->checksum = 0;
            uint16_t tcp_checksum = pseudo_header_checksum(
                src_ip, dst_ip, 6, tcp_header_len,
                (uint8_t*)new_tcp, seg_size
            );
            new_tcp->checksum = tcp_checksum;

            // Рассчитываем checksum IP
            new_ip->checksum = calculate_checksum(new_packet.data(), ip_header_len);

            // Создаем пакет
            auto new_packet_obj = std::make_shared<Packet>(
                new_packet.data(), new_packet.size()
            );
            result.push_back(new_packet_obj);

            offset += seg_size;
            seg_count++;
        }

        return result;
    }
};

// В классе FragmentationModifier добавляем реальную реализацию TCP сегментации
ModificationResult FragmentationModifier::segment_tcp(PacketPtr packet) {
    ModificationResult result;
    result.success = true;
    
    auto segments = TCPSegmenter::segment_tcp_packet(packet, m_fragment_size);
    result.packets = segments;
    
    result.description = "TCP сегментирован на " + std::to_string(segments.size()) + " частей";
    
    return result;
}