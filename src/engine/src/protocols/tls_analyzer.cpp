#include "../../include/protocols.hpp"
#include <cstring>
#include <vector>
#include <map>

TLSParser::TLSParser() {}

bool TLSParser::parse_client_hello(const uint8_t* data, size_t len, ClientHello& hello) {
    if (len < 42) return false;  // Минимальный размер ClientHello
    
    size_t offset = 0;
    
    // TLS record header
    tls_record_header* record = (tls_record_header*)data;
    if (record->content_type != 0x16) return false;  // Not handshake
    
    offset += sizeof(tls_record_header);
    
    // Handshake header
    tls_handshake_header* handshake = (tls_handshake_header*)(data + offset);
    if (handshake->msg_type != 0x01) return false;  // Not client hello
    
    offset += sizeof(tls_handshake_header);
    
    // ClientHello fields
    hello.version = ntohs(*(uint16_t*)(data + offset));
    offset += 2;
    
    // Random (32 bytes)
    hello.random.assign(data + offset, data + offset + 32);
    offset += 32;
    
    // Session ID
    uint8_t session_id_len = data[offset++];
    if (session_id_len > 0) {
        // Skip session ID
        offset += session_id_len;
    }
    
    // Cipher suites
    uint16_t cipher_suites_len = ntohs(*(uint16_t*)(data + offset));
    offset += 2;
    
    for (size_t i = 0; i < cipher_suites_len / 2; i++) {
        uint16_t suite = ntohs(*(uint16_t*)(data + offset + i * 2));
        hello.cipher_suites.push_back(suite);
    }
    offset += cipher_suites_len;
    
    // Compression methods
    uint8_t comp_methods_len = data[offset++];
    hello.compression_methods.assign(data + offset, data + offset + comp_methods_len);
    offset += comp_methods_len;
    
    // Extensions
    if (offset + 2 <= len) {
        uint16_t extensions_len = ntohs(*(uint16_t*)(data + offset));
        offset += 2;
        
        if (offset + extensions_len <= len) {
            parse_extensions(data + offset, extensions_len, hello.extensions);
        }
    }
    
    // Extract SNI
    extract_sni(hello, hello.sni);
    
    return true;
}

bool TLSParser::parse_extensions(const uint8_t* data, size_t len, 
                                 std::map<uint16_t, std::vector<uint8_t>>& extensions) {
    size_t offset = 0;
    
    while (offset + 4 <= len) {
        uint16_t type = ntohs(*(uint16_t*)(data + offset));
        uint16_t ext_len = ntohs(*(uint16_t*)(data + offset + 2));
        offset += 4;
        
        if (offset + ext_len <= len) {
            extensions[type].assign(data + offset, data + offset + ext_len);
            offset += ext_len;
        } else {
            break;
        }
    }
    
    return true;
}

bool TLSParser::extract_sni(const ClientHello& hello, std::string& sni) {
    auto it = hello.extensions.find(0x00);  // SNI extension
    if (it == hello.extensions.end()) return false;
    
    const std::vector<uint8_t>& ext_data = it->second;
    if (ext_data.size() < 5) return false;
    
    size_t offset = 0;
    uint16_t list_len = ntohs(*(uint16_t*)(ext_data.data() + offset));
    offset += 2;
    
    while (offset + 3 <= list_len + 2) {
        uint8_t name_type = ext_data[offset++];
        if (name_type != 0x00) {  // host_name
            offset += 2 + ntohs(*(uint16_t*)(ext_data.data() + offset));
            continue;
        }
        
        uint16_t name_len = ntohs(*(uint16_t*)(ext_data.data() + offset));
        offset += 2;
        
        if (offset + name_len <= ext_data.size()) {
            sni.assign(ext_data.begin() + offset, ext_data.begin() + offset + name_len);
            return true;
        }
    }
    
    return false;
}

bool TLSParser::parse_records(const uint8_t* data, size_t len, std::vector<Record>& records) {
    size_t offset = 0;
    
    while (offset + 5 <= len) {
        Record rec;
        rec.type = data[offset];
        rec.version = ntohs(*(uint16_t*)(data + offset + 1));
        rec.length = ntohs(*(uint16_t*)(data + offset + 3));
        offset += 5;
        
        if (offset + rec.length <= len) {
            rec.data.assign(data + offset, data + offset + rec.length);
            records.push_back(rec);
            offset += rec.length;
        } else {
            break;
        }
    }
    
    return !records.empty();
}

bool TLSParser::obfuscate_sni(std::vector<uint8_t>& data) {
    // Находим и обфусцируем SNI
    ClientHello hello;
    if (!parse_client_hello(data.data(), data.size(), hello)) {
        return false;
    }
    
    if (hello.sni.empty()) return false;
    
    // Обфускация: разбиваем SNI на части, добавляем случайные символы
    std::string obfuscated;
    for (char c : hello.sni) {
        obfuscated += c;
        if (rand() % 3 == 0) {
            obfuscated += '.';  // Добавляем точки для обфускации
        }
    }
    
    // Здесь нужно найти и заменить SNI в данных
    // Это сложная операция, требующая точного позиционирования
    
    return true;
}

bool TLSParser::split_record(const Record& record, std::vector<Record>& fragments) {
    const size_t MAX_FRAGMENT_SIZE = 256;
    
    if (record.length <= MAX_FRAGMENT_SIZE) {
        fragments.push_back(record);
        return true;
    }
    
    size_t offset = 0;
    while (offset < record.data.size()) {
        Record frag;
        frag.type = record.type;
        frag.version = record.version;
        
        size_t frag_size = std::min(MAX_FRAGMENT_SIZE, record.data.size() - offset);
        frag.length = frag_size;
        frag.data.assign(record.data.begin() + offset, 
                        record.data.begin() + offset + frag_size);
        
        fragments.push_back(frag);
        offset += frag_size;
    }
    
    return true;
}

bool TLSParser::add_fake_record(std::vector<uint8_t>& data) {
    // Добавляем фейковый TLS record в начало или конец
    std::vector<uint8_t> fake;
    
    // Content type: 0x17 (application data)
    fake.push_back(0x17);
    
    // Version: TLS 1.2
    fake.push_back(0x03);
    fake.push_back(0x03);
    
    // Length: 16 bytes of fake data
    fake.push_back(0x00);
    fake.push_back(0x10);
    
    // Fake data
    for (int i = 0; i < 16; i++) {
        fake.push_back(rand() & 0xFF);
    }
    
    // Insert at beginning
    data.insert(data.begin(), fake.begin(), fake.end());
    
    return true;
}

QUICParser::QUICParser() {}

bool QUICParser::parse_packet(const uint8_t* data, size_t len, Packet& pkt) {
    if (len < 1) return false;
    
    uint8_t first_byte = data[0];
    bool is_long_header = (first_byte & 0x80) != 0;
    
    if (is_long_header) {
        return parse_long_header(data, len, pkt);
    } else {
        return parse_short_header(data, len, pkt);
    }
}

bool QUICParser::parse_long_header(const uint8_t* data, size_t len, Packet& pkt) {
    if (len < 5) return false;
    
    uint8_t first_byte = data[0];
    pkt.type = (first_byte >> 4) & 0x07;
    pkt.version = ntohl(*(uint32_t*)(data + 1));
    
    size_t offset = 5;
    
    // Destination Connection ID
    if (offset >= len) return false;
    uint8_t dcid_len = data[offset++];
    if (offset + dcid_len > len) return false;
    pkt.connection_id.assign(data + offset, data + offset + dcid_len);
    offset += dcid_len;
    
    // Source Connection ID (if present)
    if (offset >= len) return false;
    uint8_t scid_len = data[offset++];
    offset += scid_len;  // Skip source CID
    
    // Payload
    if (offset < len) {
        pkt.payload.assign(data + offset, data + len);
    }
    
    return true;
}

bool QUICParser::parse_short_header(const uint8_t* data, size_t len, Packet& pkt) {
    // Short header - just payload
    pkt.type = 0xFF;  // Short header
    pkt.version = 0;
    pkt.payload.assign(data, data + len);
    return true;
}

bool QUICParser::is_initial_packet(const Packet& pkt) const {
    return pkt.type == 0x00;  // Initial packet type
}