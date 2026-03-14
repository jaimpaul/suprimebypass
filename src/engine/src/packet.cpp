#include "../include/packet.hpp"
#include <cstring>
#include <sstream>
#include <iomanip>
#include <random>

// Конструктор по умолчанию
Packet::Packet() 
    : m_original_len(0)
    , m_ip_header(nullptr)
    , m_tcp_header(nullptr)
    , m_payload(nullptr)
    , m_payload_len(0)
    , m_has_ethernet(false)
    , m_has_ipv4(false)
    , m_has_tcp(false)
    , m_has_tls(false)
    , m_src_ip(0)
    , m_dst_ip(0)
    , m_src_port(0)
    , m_dst_port(0)
    , m_protocol(0)
    , m_modified(false)
    , m_timestamp(std::chrono::steady_clock::now()) {
}

// Конструктор с данными
Packet::Packet(const uint8_t* data, size_t length)
    : m_raw_data(data, data + length)
    , m_original_len(length)
    , m_ip_header(nullptr)
    , m_tcp_header(nullptr)
    , m_payload(nullptr)
    , m_payload_len(0)
    , m_has_ethernet(false)
    , m_has_ipv4(false)
    , m_has_tcp(false)
    , m_has_tls(false)
    , m_src_ip(0)
    , m_dst_ip(0)
    , m_src_port(0)
    , m_dst_port(0)
    , m_protocol(0)
    , m_modified(false)
    , m_timestamp(std::chrono::steady_clock::now()) {
    
    parse();
}

// Конструктор копирования
Packet::Packet(const Packet& other)
    : m_raw_data(other.m_raw_data)
    , m_original_len(other.m_original_len)
    , m_ip_header(nullptr)
    , m_tcp_header(nullptr)
    , m_payload(nullptr)
    , m_payload_len(0)
    , m_has_ethernet(other.m_has_ethernet)
    , m_has_ipv4(other.m_has_ipv4)
    , m_has_tcp(other.m_has_tcp)
    , m_has_tls(other.m_has_tls)
    , m_src_ip(other.m_src_ip)
    , m_dst_ip(other.m_dst_ip)
    , m_src_port(other.m_src_port)
    , m_dst_port(other.m_dst_port)
    , m_protocol(other.m_protocol)
    , m_modified(other.m_modified)
    , m_timestamp(other.m_timestamp) {
    
    // Переустанавливаем указатели на новые данные
    parse();
}

// Оператор присваивания
Packet& Packet::operator=(const Packet& other) {
    if (this != &other) {
        m_raw_data = other.m_raw_data;
        m_original_len = other.m_original_len;
        m_has_ethernet = other.m_has_ethernet;
        m_has_ipv4 = other.m_has_ipv4;
        m_has_tcp = other.m_has_tcp;
        m_has_tls = other.m_has_tls;
        m_src_ip = other.m_src_ip;
        m_dst_ip = other.m_dst_ip;
        m_src_port = other.m_src_port;
        m_dst_port = other.m_dst_port;
        m_protocol = other.m_protocol;
        m_modified = other.m_modified;
        m_timestamp = other.m_timestamp;
        
        // Переустанавливаем указатели
        parse();
    }
    return *this;
}

// Парсинг пакета
bool Packet::parse() {
    m_ip_header = nullptr;
    m_tcp_header = nullptr;
    m_payload = nullptr;
    m_payload_len = 0;
    
    size_t offset = 0;
    
    // Проверяем, есть ли Ethernet заголовок
    if (m_raw_data.size() >= sizeof(ethernet_header)) {
        ethernet_header* eth = reinterpret_cast<ethernet_header*>(m_raw_data.data());
        if (ntohs(eth->ether_type) == 0x0800) {  // IPv4
            m_has_ethernet = true;
            offset += sizeof(ethernet_header);
        }
    }
    
    // Парсим IPv4
    if (m_raw_data.size() - offset >= sizeof(ipv4_header)) {
        m_ip_header = reinterpret_cast<ipv4_header*>(m_raw_data.data() + offset);
        
        // Проверяем версию
        if (m_ip_header->version() == 4) {
            m_has_ipv4 = true;
            m_src_ip = m_ip_header->src_addr;
            m_dst_ip = m_ip_header->dst_addr;
            m_protocol = m_ip_header->protocol;
            
            size_t ip_header_len = m_ip_header->header_length();
            offset += ip_header_len;
            
            // Парсим TCP
            if (m_protocol == 6 && m_raw_data.size() - offset >= sizeof(tcp_header)) {
                m_tcp_header = reinterpret_cast<tcp_header*>(m_raw_data.data() + offset);
                m_has_tcp = true;
                
                m_src_port = ntohs(m_tcp_header->src_port);
                m_dst_port = ntohs(m_tcp_header->dst_port);
                
                size_t tcp_header_len = m_tcp_header->data_offset() * 4;
                offset += tcp_header_len;
                
                // Остальное - payload
                if (offset < m_raw_data.size()) {
                    m_payload = m_raw_data.data() + offset;
                    m_payload_len = m_raw_data.size() - offset;
                    
                    // Проверяем на TLS
                    if (m_payload_len >= sizeof(tls_record_header)) {
                        tls_record_header* tls = reinterpret_cast<tls_record_header*>(m_payload);
                        if (tls->content_type >= 0x14 && tls->content_type <= 0x18) {
                            m_has_tls = true;
                        }
                    }
                }
            }
        }
    }
    
    return m_has_ipv4;
}

// Проверка на TLS
bool Packet::is_tls() const {
    if (!m_has_tls) return false;
    
    // Дополнительная проверка по порту
    return (m_dst_port == 443 || m_dst_port == 3443 || 
            m_src_port == 443 || m_src_port == 3443);
}

// Проверка на HTTP
bool Packet::is_http() const {
    if (m_payload_len < 4) return false;
    
    // Проверяем методы HTTP
    const char* methods[] = {"GET ", "POST", "HEAD", "PUT ", "DELE", 
                             "OPTI", "PATC", "HTTP/"};
    
    for (const char* method : methods) {
        if (memcmp(m_payload, method, 4) == 0) {
            return true;
        }
    }
    
    return false;
}

// Преобразование IP в строку
std::string Packet::src_ip_str() const {
    std::stringstream ss;
    ss << ((m_src_ip >> 0) & 0xFF) << "."
       << ((m_src_ip >> 8) & 0xFF) << "."
       << ((m_src_ip >> 16) & 0xFF) << "."
       << ((m_src_ip >> 24) & 0xFF);
    return ss.str();
}

std::string Packet::dst_ip_str() const {
    std::stringstream ss;
    ss << ((m_dst_ip >> 0) & 0xFF) << "."
       << ((m_dst_ip >> 8) & 0xFF) << "."
       << ((m_dst_ip >> 16) & 0xFF) << "."
       << ((m_dst_ip >> 24) & 0xFF);
    return ss.str();
}

// Установка TTL
void Packet::set_ttl(uint8_t ttl) {
    if (m_ip_header) {
        m_ip_header->ttl = ttl;
        m_modified = true;
    }
}

// Расчет IP checksum
uint16_t Packet::calculate_ip_checksum(const uint8_t* data, size_t len) {
    uint32_t sum = 0;
    
    for (size_t i = 0; i < len; i += 2) {
        uint16_t word = (data[i] << 8) | (i + 1 < len ? data[i + 1] : 0);
        sum += word;
    }
    
    while (sum >> 16) {
        sum = (sum & 0xFFFF) + (sum >> 16);
    }
    
    return ~sum;
}

// Расчет TCP checksum (с учетом псевдо-заголовка)
uint16_t Packet::calculate_tcp_checksum(const ipv4_header* ip, const tcp_header* tcp,
                                        const uint8_t* payload, size_t payload_len) {
    // Псевдо-заголовок IPv4
    struct {
        uint32_t src_addr;
        uint32_t dst_addr;
        uint8_t zero;
        uint8_t protocol;
        uint16_t tcp_length;
    } pseudo;
    
    pseudo.src_addr = ip->src_addr;
    pseudo.dst_addr = ip->dst_addr;
    pseudo.zero = 0;
    pseudo.protocol = ip->protocol;
    pseudo.tcp_length = htons(sizeof(tcp_header) + payload_len);
    
    uint32_t sum = 0;
    const uint16_t* ptr = reinterpret_cast<const uint16_t*>(&pseudo);
    for (size_t i = 0; i < sizeof(pseudo) / 2; i++) {
        sum += ptr[i];
    }
    
    ptr = reinterpret_cast<const uint16_t*>(tcp);
    for (size_t i = 0; i < sizeof(tcp_header) / 2; i++) {
        sum += ptr[i];
    }
    
    ptr = reinterpret_cast<const uint16_t*>(payload);
    for (size_t i = 0; i < payload_len / 2; i++) {
        sum += ptr[i];
    }
    
    if (payload_len % 2) {
        sum += payload[payload_len - 1] << 8;
    }
    
    while (sum >> 16) {
        sum = (sum & 0xFFFF) + (sum >> 16);
    }
    
    return ~sum;
}

// Обновление всех checksum
void Packet::update_checksums() {
    if (m_ip_header) {
        // Обнуляем checksum перед расчетом
        m_ip_header->checksum = 0;
        m_ip_header->checksum = calculate_ip_checksum(
            reinterpret_cast<uint8_t*>(m_ip_header), 
            m_ip_header->header_length()
        );
    }
    
    if (m_tcp_header) {
        // Обнуляем checksum
        m_tcp_header->checksum = 0;
        
        // Рассчитываем с псевдо-заголовком
        m_tcp_header->checksum = calculate_tcp_checksum(
            m_ip_header, m_tcp_header, m_payload, m_payload_len
        );
    }
}

// Модификация payload
bool Packet::modify_payload(size_t offset, const uint8_t* data, size_t len) {
    if (!m_payload || offset + len > m_payload_len) {
        return false;
    }
    
    memcpy(m_payload + offset, data, len);
    m_modified = true;
    
    return true;
}

// Вставка данных в payload
bool Packet::insert_data(size_t offset, const uint8_t* data, size_t len) {
    if (!m_payload || offset > m_payload_len) {
        return false;
    }
    
    size_t new_payload_len = m_payload_len + len;
    size_t new_total_len = m_raw_data.size() + len;
    
    std::vector<uint8_t> new_data(new_total_len);
    
    // Копируем все до заголовков
    size_t headers_len = m_payload - m_raw_data.data();
    memcpy(new_data.data(), m_raw_data.data(), headers_len);
    
    // Копируем старый payload до offset
    memcpy(new_data.data() + headers_len, m_payload, offset);
    
    // Вставляем новые данные
    memcpy(new_data.data() + headers_len + offset, data, len);
    
    // Копируем остаток старого payload
    memcpy(new_data.data() + headers_len + offset + len, 
           m_payload + offset, m_payload_len - offset);
    
    // Обновляем длину в IP заголовке
    if (m_ip_header) {
        m_ip_header->total_length = htons(ntohs(m_ip_header->total_length) + len);
    }
    
    m_raw_data = std::move(new_data);
    m_modified = true;
    
    // Перепарсиваем пакет
    parse();
    
    return true;
}

// Удаление данных из payload
bool Packet::remove_data(size_t offset, size_t len) {
    if (!m_payload || offset + len > m_payload_len || len == 0) {
        return false;
    }
    
    size_t new_payload_len = m_payload_len - len;
    size_t new_total_len = m_raw_data.size() - len;
    
    std::vector<uint8_t> new_data(new_total_len);
    
    // Копируем все до заголовков
    size_t headers_len = m_payload - m_raw_data.data();
    memcpy(new_data.data(), m_raw_data.data(), headers_len);
    
    // Копируем payload до offset
    memcpy(new_data.data() + headers_len, m_payload, offset);
    
    // Копируем остаток после удаленных данных
    memcpy(new_data.data() + headers_len + offset,
           m_payload + offset + len, m_payload_len - offset - len);
    
    // Обновляем длину в IP заголовке
    if (m_ip_header) {
        m_ip_header->total_length = htons(ntohs(m_ip_header->total_length) - len);
    }
    
    m_raw_data = std::move(new_data);
    m_modified = true;
    
    // Перепарсиваем пакет
    parse();
    
    return true;
}

// Фрагментация IP пакета
bool Packet::fragment(size_t mtu, std::vector<PacketPtr>& fragments) {
    if (!m_ip_header || mtu < 576) {  // Минимальный MTU
        return false;
    }
    
    size_t ip_header_len = m_ip_header->header_length();
    size_t data_len = ntohs(m_ip_header->total_length) - ip_header_len;
    size_t max_fragment_data = (mtu - ip_header_len) & ~7;  // Выравнивание по 8 байт
    
    if (data_len <= max_fragment_data) {
        return false;  // Не нужна фрагментация
    }
    
    uint16_t ip_id = m_ip_header->id;
    uint16_t fragment_offset = 0;
    size_t remaining = data_len;
    size_t offset = 0;
    
    while (remaining > 0) {
        size_t fragment_data_len = std::min(remaining, max_fragment_data);
        bool more_fragments = (remaining > fragment_data_len);
        
        // Создаем фрагмент
        size_t fragment_len = ip_header_len + fragment_data_len;
        std::vector<uint8_t> fragment_data(fragment_len);
        
        // Копируем IP заголовок
        memcpy(fragment_data.data(), m_ip_header, ip_header_len);
        
        // Копируем данные
        memcpy(fragment_data.data() + ip_header_len, 
               m_payload + offset, fragment_data_len);
        
        // Создаем пакет-фрагмент
        auto fragment = std::make_shared<Packet>(
            fragment_data.data(), fragment_data.size()
        );
        
        // Модифицируем заголовок фрагмента
        ipv4_header* frag_ip = fragment->ip_header();
        frag_ip->total_length = htons(ip_header_len + fragment_data_len);
        frag_ip->flags_fragment = htons(
            (more_fragments ? 0x2000 : 0) | (fragment_offset / 8)
        );
        frag_ip->id = ip_id;
        
        // Пересчитываем checksum
        frag_ip->checksum = 0;
        frag_ip->checksum = calculate_ip_checksum(
            reinterpret_cast<uint8_t*>(frag_ip), ip_header_len
        );
        
        fragments.push_back(fragment);
        
        remaining -= fragment_data_len;
        offset += fragment_data_len;
        fragment_offset += fragment_data_len;
    }
    
    return true;
}

// Генерация ID соединения
uint64_t Packet::connection_id() const {
    return generate_connection_id();
}

uint64_t Packet::generate_connection_id() const {
    uint64_t id = 0;
    id |= (static_cast<uint64_t>(m_src_ip) << 32);
    id |= (static_cast<uint64_t>(m_dst_ip));
    id ^= (static_cast<uint64_t>(m_src_port) << 16);
    id ^= static_cast<uint64_t>(m_dst_port);
    return id;
}

// Пересборка пакета
void Packet::rebuild() {
    // Ничего не делаем, т.к. данные уже в m_raw_data
    // Просто пересчитываем checksum если нужно
    if (m_modified) {
        update_checksums();
    }
}