#ifndef SUPREME_BYPASS_PACKET_HPP
#define SUPREME_BYPASS_PACKET_HPP

#pragma once
#include <windows.h>
#include <cstdint>
#include <vector>
#include <memory>
#include <chrono>
#include <string>
#include <algorithm>
#include <cstring>

// Выравнивание для прямого доступа к заголовкам
#pragma pack(push, 1)

// Ethernet заголовок (14 байт)
struct ethernet_header {
    uint8_t  dest_mac[6];      // MAC-адрес назначения
    uint8_t  src_mac[6];       // MAC-адрес источника
    uint16_t ether_type;        // Тип протокола (0x0800 = IPv4)
};

// IPv4 заголовок (20 байт + опции)
struct ipv4_header {
    uint8_t  version_ihl;       // Version (4 bits) + IHL (4 bits)
    uint8_t  tos;               // Type of Service
    uint16_t total_length;       // Total length
    uint16_t id;                 // Identification
    uint16_t flags_fragment;     // Flags (3 bits) + Fragment offset (13 bits)
    uint8_t  ttl;                // Time to Live
    uint8_t  protocol;           // Protocol (6 = TCP, 17 = UDP)
    uint16_t checksum;           // Header checksum
    uint32_t src_addr;           // Source IP address
    uint32_t dst_addr;           // Destination IP address
    
    // Функции для работы с полями
    uint8_t header_length() const { return (version_ihl & 0x0F) * 4; }
    uint8_t version() const { return (version_ihl >> 4) & 0x0F; }
    bool is_fragment() const { return (flags_fragment & htons(0x2000)) != 0; }
    uint16_t fragment_offset() const { return flags_fragment & htons(0x1FFF); }
};

// TCP заголовок (20 байт + опции)
struct tcp_header {
    uint16_t src_port;           // Source port
    uint16_t dst_port;           // Destination port
    uint32_t seq_num;            // Sequence number
    uint32_t ack_num;            // Acknowledgment number
    uint16_t data_offset_flags;  // Data offset (4 bits) + Reserved + Flags (12 bits)
    uint16_t window;              // Window size
    uint16_t checksum;            // Checksum
    uint16_t urgent_ptr;          // Urgent pointer
    
    // Функции для работы с флагами
    uint8_t data_offset() const { return (data_offset_flags >> 12) & 0x0F; }
    uint8_t flags() const { return (data_offset_flags >> 8) & 0x3F; }
    bool fin() const { return (flags() & 0x01) != 0; }
    bool syn() const { return (flags() & 0x02) != 0; }
    bool rst() const { return (flags() & 0x04) != 0; }
    bool psh() const { return (flags() & 0x08) != 0; }
    bool ack() const { return (flags() & 0x10) != 0; }
    bool urg() const { return (flags() & 0x20) != 0; }
};

// TLS заголовок
struct tls_record_header {
    uint8_t  content_type;       // 0x16 = handshake, 0x17 = application data
    uint16_t version;            // 0x0301 = TLS 1.0, 0x0303 = TLS 1.2, 0x0304 = TLS 1.3
    uint16_t length;             // Длина данных
};

// TLS handshake заголовок
struct tls_handshake_header {
    uint8_t  msg_type;           // 0x01 = client hello, 0x02 = server hello
    uint8_t  length[3];          // Длина handshake сообщения
    uint16_t version;            // Версия
};

#pragma pack(pop)

// Типы протоколов
enum class ProtocolType {
    UNKNOWN,
    IPv4,
    TCP,
    UDP,
    TLS,
    HTTP,
    HTTPS,
    QUIC
};

// Класс для работы с пакетами
class Packet {
public:
    // Конструкторы
    Packet();
    explicit Packet(const uint8_t* data, size_t length);
    Packet(const Packet& other);
    Packet& operator=(const Packet& other);
    
    // Парсинг заголовков
    bool parse();
    bool parse_ethernet();
    bool parse_ipv4();
    bool parse_tcp();
    bool parse_tls();
    bool parse_http();
    
    // Проверки протоколов
    bool is_ipv4() const { return m_has_ipv4; }
    bool is_tcp() const { return m_has_tcp; }
    bool is_tls() const;
    bool is_http() const;
    bool is_quic() const { return m_udp && (m_dst_port == 443 || m_dst_port == 80); }
    
    // Геттеры для заголовков
    ipv4_header* ip_header() { return m_ip_header; }
    const ipv4_header* ip_header() const { return m_ip_header; }
    
    tcp_header* tcp_header() { return m_tcp_header; }
    const tcp_header* tcp_header() const { return m_tcp_header; }
    
    uint8_t* payload() { return m_payload; }
    const uint8_t* payload() const { return m_payload; }
    size_t payload_length() const { return m_payload_len; }
    
    // Работа с портами
    uint16_t src_port() const { return m_src_port; }
    uint16_t dst_port() const { return m_dst_port; }
    
    // Работа с IP адресами
    uint32_t src_ip() const { return m_src_ip; }
    uint32_t dst_ip() const { return m_dst_ip; }
    std::string src_ip_str() const;
    std::string dst_ip_str() const;
    
    // Модификация пакета
    void set_ttl(uint8_t ttl);
    void set_ip_checksum();
    void set_tcp_checksum();
    void update_checksums();
    
    // Модификация данных
    bool modify_payload(size_t offset, const uint8_t* data, size_t len);
    bool insert_data(size_t offset, const uint8_t* data, size_t len);
    bool remove_data(size_t offset, size_t len);
    
    // Фрагментация
    bool fragment(size_t mtu, std::vector<std::shared_ptr<Packet>>& fragments);
    bool fragment_tcp_segment(size_t segment_size, std::vector<std::shared_ptr<Packet>>& segments);
    
    // Сборка пакета обратно в сырые данные
    void rebuild();
    
    // Сырые данные
    const uint8_t* raw_data() const { return m_raw_data.data(); }
    size_t raw_length() const { return m_raw_data.size(); }
    
    // Идентификатор соединения (для отслеживания потоков)
    uint64_t connection_id() const;
    
    // Временная метка
    std::chrono::steady_clock::time_point timestamp() const { return m_timestamp; }
    
    // Статистика
    size_t original_length() const { return m_original_len; }
    bool was_modified() const { return m_modified; }
    
private:
    std::vector<uint8_t> m_raw_data;           // Сырые данные пакета
    size_t m_original_len;                       // Оригинальная длина
    
    // Указатели на заголовки (указывают внутрь m_raw_data)
    ipv4_header* m_ip_header;
    tcp_header* m_tcp_header;
    uint8_t* m_payload;
    size_t m_payload_len;
    
    // Парсенные данные
    bool m_has_ethernet;
    bool m_has_ipv4;
    bool m_has_tcp;
    bool m_has_tls;
    
    uint32_t m_src_ip;
    uint32_t m_dst_ip;
    uint16_t m_src_port;
    uint16_t m_dst_port;
    uint8_t m_protocol;
    
    bool m_modified;
    std::chrono::steady_clock::time_point m_timestamp;
    
    // Внутренние методы
    uint16_t calculate_ip_checksum(const uint8_t* data, size_t len);
    uint16_t calculate_tcp_checksum(const ipv4_header* ip, const tcp_header* tcp, 
                                    const uint8_t* payload, size_t payload_len);
    uint64_t generate_connection_id() const;
};

// Умные указатели
using PacketPtr = std::shared_ptr<Packet>;
using PacketVector = std::vector<PacketPtr>;

#endif // SUPREME_BYPASS_PACKET_HPP