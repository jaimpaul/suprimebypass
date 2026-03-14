#include "../../include/modifiers.hpp"
#include <cstring>
#include <random>
#include <array>

class FakePacketGenerator {
private:
    std::mt19937 rng;
    
    // Паттерны для разных типов фейковых данных
    const std::array<uint8_t, 8> tcp_options_patterns[4] = {{
        {2, 4, 0, 0, 1, 1, 1, 1},     // MSS + NOPs
        {3, 3, 0, 1, 1, 1, 1, 1},      // WS + NOPs
        {4, 2, 0, 1, 1, 1, 1, 1},      // SACK permitted
        {8, 10, 0, 0, 0, 0, 0, 0}      // Timestamp
    }};
    
    const std::array<uint8_t, 5> tls_record_headers[3] = {{
        {0x16, 0x03, 0x03, 0x00, 0x00}, // Handshake
        {0x17, 0x03, 0x03, 0x00, 0x00}, // Application Data
        {0x14, 0x03, 0x03, 0x00, 0x00}  // Change Cipher Spec
    }};

public:
    FakePacketGenerator() : rng(std::random_device{}()) {}

    std::vector<uint8_t> generate_tcp_options(size_t size) {
        std::vector<uint8_t> data;
        data.reserve(size);
        
        while (data.size() < size) {
            // Выбираем случайный паттерн опций
            const auto& pattern = tcp_options_patterns[rng() % 4];
            
            for (size_t i = 0; i < pattern.size() && data.size() < size; i++) {
                data.push_back(pattern[i]);
                
                // Для опций с длиной, добавляем случайные данные
                if (pattern[i] == 2) { // MSS
                    if (data.size() + 2 <= size) {
                        data.push_back(rng() & 0xFF);
                        data.push_back(rng() & 0xFF);
                        i += 2;
                    }
                } else if (pattern[i] == 3) { // Window Scale
                    if (data.size() + 1 <= size) {
                        data.push_back(rng() & 0x0F);
                        i++;
                    }
                } else if (pattern[i] == 8) { // Timestamp
                    if (data.size() + 8 <= size) {
                        for (int j = 0; j < 8; j++) {
                            data.push_back(rng() & 0xFF);
                        }
                        i += 8;
                    }
                }
            }
        }
        
        return data;
    }

    std::vector<uint8_t> generate_tls_record(size_t size) {
        std::vector<uint8_t> data;
        data.reserve(size);
        
        // Выбираем случайный тип TLS записи
        const auto& header = tls_record_headers[rng() % 3];
        
        // Копируем заголовок
        for (int i = 0; i < 5 && data.size() < size; i++) {
            data.push_back(header[i]);
        }
        
        // Устанавливаем длину
        if (data.size() >= 5) {
            uint16_t record_len = std::min(0xFFFF, (int)(size - 5));
            data[3] = (record_len >> 8) & 0xFF;
            data[4] = record_len & 0xFF;
        }
        
        // Добавляем случайные данные
        while (data.size() < size) {
            data.push_back(rng() & 0xFF);
        }
        
        return data;
    }

    std::vector<uint8_t> generate_http_fake(size_t size) {
        std::vector<uint8_t> data;
        data.reserve(size);
        
        const char* fake_headers[] = {
            "X-Proxy: ",
            "X-Forwarded-For: ",
            "X-Real-IP: ",
            "Via: ",
            "X-Cache: "
        };
        
        // Выбираем случайный заголовок
        std::string header = fake_headers[rng() % 5];
        data.insert(data.end(), header.begin(), header.end());
        
        // Добавляем случайное значение
        while (data.size() < size - 2) {
            char c = "abcdefghijklmnopqrstuvwxyz0123456789."[rng() % 37];
            data.push_back(c);
        }
        
        // Добавляем \r\n
        data.push_back('\r');
        data.push_back('\n');
        
        return data;
    }

    std::vector<uint8_t> generate_random_data(size_t size) {
        std::vector<uint8_t> data(size);
        for (size_t i = 0; i < size; i++) {
            data[i] = rng() & 0xFF;
        }
        return data;
    }

    bool create_fake_packet(PacketPtr original, const std::vector<uint8_t>& fake_data,
                            PacketPtr& fake_packet, uint32_t seq_offset) {
        
        if (!original->is_ipv4() || !original->is_tcp()) {
            return false;
        }

        // Копируем IP заголовок
        const uint8_t* ip_start = original->raw_data();
        size_t ip_header_len = original->ip_header()->header_length();
        
        // Копируем TCP заголовок
        const uint8_t* tcp_start = ip_start + ip_header_len;
        size_t tcp_header_len = original->tcp_header()->data_offset() * 4;

        // Создаем новый пакет
        size_t new_packet_len = ip_header_len + tcp_header_len + fake_data.size();
        std::vector<uint8_t> new_packet(new_packet_len);

        // Копируем IP заголовок
        memcpy(new_packet.data(), ip_start, ip_header_len);
        
        // Копируем TCP заголовок
        memcpy(new_packet.data() + ip_header_len, tcp_start, tcp_header_len);
        
        // Добавляем фейковые данные
        memcpy(new_packet.data() + ip_header_len + tcp_header_len,
               fake_data.data(), fake_data.size());

        // Модифицируем IP заголовок
        ipv4_header* ip = (ipv4_header*)new_packet.data();
        ip->total_length = htons(ip_header_len + tcp_header_len + fake_data.size());
        ip->id = htons(ntohs(ip->id) + 100); // Увеличиваем ID
        
        // Модифицируем TCP заголовок
        tcp_header* tcp = (tcp_header*)(new_packet.data() + ip_header_len);
        
        // Изменяем SEQ номер
        uint32_t orig_seq = ntohl(tcp->seq_num);
        tcp->seq_num = htonl(orig_seq + seq_offset);
        
        // Устанавливаем флаги
        uint16_t flags = ntohs(tcp->data_offset_flags);
        flags |= 0x0008; // PSH
        if (rng() % 3 == 0) {
            flags |= 0x0010; // ACK
        }
        tcp->data_offset_flags = htons(flags);
        
        // Пересчитываем checksum
        // В реальном коде здесь должен быть полный расчет checksum
        
        fake_packet = std::make_shared<Packet>(new_packet.data(), new_packet.size());
        return true;
    }
};

// В классе FakeSegmentModifier используем генератор
ModificationResult FakeSegmentModifier::modify(PacketPtr packet) {
    auto start = std::chrono::steady_clock::now();
    ModificationResult result;
    
    static FakePacketGenerator generator;
    
    if (!packet->is_tcp()) {
        result.packets.push_back(packet);
        return result;
    }

    std::vector<PacketPtr> packets;
    packets.push_back(packet);

    // Генерируем фейковые пакеты
    for (int i = 0; i < m_count; i++) {
        std::vector<uint8_t> fake_data;
        
        // Выбираем тип фейковых данных
        switch (i % 3) {
            case 0:
                fake_data = generator.generate_tcp_options(m_fake_size);
                break;
            case 1:
                fake_data = generator.generate_tls_record(m_fake_size);
                break;
            case 2:
                fake_data = generator.generate_http_fake(m_fake_size);
                break;
        }

        PacketPtr fake_packet;
        if (generator.create_fake_packet(packet, fake_data, fake_packet, 
                                         1000 + i * 100)) {
            
            // Вставляем в нужном месте
            switch (m_type) {
                case FakeType::BEFORE_DATA:
                    packets.insert(packets.begin() + i, fake_packet);
                    break;
                case FakeType::AFTER_DATA:
                    packets.push_back(fake_packet);
                    break;
                case FakeType::INTERLEAVED:
                    if (i < packets.size()) {
                        packets.insert(packets.begin() + i * 2, fake_packet);
                    }
                    break;
                case FakeType::MULTI_DISORDER:
                    packets.push_back(fake_packet);
                    break;
            }
        }
    }

    // Для MULTI_DISORDER перемешиваем пакеты
    if (m_type == FakeType::MULTI_DISORDER && packets.size() > 1) {
        std::shuffle(packets.begin(), packets.end(), 
                    std::mt19937(std::random_device{}()));
    }

    result.packets = packets;
    result.success = true;
    result.description = "Сгенерировано " + std::to_string(m_count) + 
                         " фейковых пакетов, режим: " + std::to_string((int)m_type);

    auto end = std::chrono::steady_clock::now();
    result.processing_time_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
        end - start).count();

    m_stats.packets_processed++;
    if (result.success) {
        m_stats.packets_modified++;
    }

    return result;
}