#include "../../include/protocols.hpp"
#include <cstring>

// Дополнительные функции для работы с IP
namespace IPParser {

// Проверка, является ли IP приватным
bool is_private_ip(uint32_t ip) {
    uint8_t a = (ip >> 24) & 0xFF;
    uint8_t b = (ip >> 16) & 0xFF;
    
    // 10.0.0.0/8
    if (a == 10) return true;
    
    // 172.16.0.0/12
    if (a == 172 && (b >= 16 && b <= 31)) return true;
    
    // 192.168.0.0/16
    if (a == 192 && b == 168) return true;
    
    // 127.0.0.0/8
    if (a == 127) return true;
    
    return false;
}

// Проверка, является ли IP мультикастным
bool is_multicast_ip(uint32_t ip) {
    uint8_t a = (ip >> 24) & 0xFF;
    return (a >= 224 && a <= 239);
}

// Получение страны по IP (упрощенно)
std::string get_country_by_ip(uint32_t ip) {
    // В реальном проекте здесь была бы загрузка GeoIP базы
    // Пока возвращаем заглушку
    return "RU";
}

// Получение ASN по IP
uint32_t get_asn_by_ip(uint32_t ip) {
    // Заглушка
    return 0;
}

// Разбор опций IP
bool parse_ip_options(const uint8_t* data, size_t len, 
                      std::vector<std::pair<uint8_t, std::vector<uint8_t>>>& options) {
    size_t offset = 0;
    
    while (offset < len) {
        if (offset + 1 > len) break;
        
        uint8_t opt_type = data[offset];
        
        if (opt_type == 0) {  // End of options
            break;
        }
        
        if (opt_type == 1) {  // No operation
            options.push_back({opt_type, {}});
            offset += 1;
            continue;
        }
        
        if (offset + 1 > len) break;
        uint8_t opt_len = data[offset + 1];
        
        if (opt_len < 2 || offset + opt_len > len) break;
        
        std::vector<uint8_t> opt_data(data + offset + 2, data + offset + opt_len);
        options.push_back({opt_type, opt_data});
        
        offset += opt_len;
    }
    
    return true;
}

} // namespace IPParser