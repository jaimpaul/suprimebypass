#ifndef SUPREME_BYPASS_PROTOCOLS_HPP
#define SUPREME_BYPASS_PROTOCOLS_HPP

#include "packet.hpp"
#include <string>
#include <vector>
#include <map>

// HTTP парсер
class HTTPParser {
public:
    HTTPParser();
    
    struct Request {
        std::string method;      // GET, POST, etc
        std::string path;        // /index.html
        std::string version;     // HTTP/1.1
        std::map<std::string, std::string> headers;
        std::vector<uint8_t> body;
        
        bool has_header(const std::string& name) const;
        std::string get_header(const std::string& name) const;
    };
    
    struct Response {
        std::string version;
        int status_code;
        std::string status_text;
        std::map<std::string, std::string> headers;
        std::vector<uint8_t> body;
    };
    
    bool parse_request(const uint8_t* data, size_t len, Request& req);
    bool parse_response(const uint8_t* data, size_t len, Response& resp);
    
    // Модификация HTTP
    bool modify_host_header(std::vector<uint8_t>& data, const std::string& new_host);
    bool remove_header(std::vector<uint8_t>& data, const std::string& header_name);
    bool add_header(std::vector<uint8_t>& data, const std::string& name, const std::string& value);
    
private:
    std::string read_line(const uint8_t* data, size_t& pos, size_t len);
    bool parse_headers(const uint8_t* data, size_t& pos, size_t len, 
                       std::map<std::string, std::string>& headers);
};

// TLS парсер
class TLSParser {
public:
    TLSParser();
    
    struct ClientHello {
        uint16_t version;
        std::vector<uint8_t> random;
        std::vector<uint16_t> cipher_suites;
        std::vector<uint8_t> compression_methods;
        std::map<uint16_t, std::vector<uint8_t>> extensions;
        std::string sni;  // Server Name Indication
    };
    
    struct Record {
        uint8_t type;
        uint16_t version;
        uint16_t length;
        std::vector<uint8_t> data;
    };
    
    bool parse_client_hello(const uint8_t* data, size_t len, ClientHello& hello);
    bool parse_records(const uint8_t* data, size_t len, std::vector<Record>& records);
    
    // Модификация TLS
    bool obfuscate_sni(std::vector<uint8_t>& data);  // Обфускация SNI
    bool split_record(const Record& record, std::vector<Record>& fragments);
    bool add_fake_record(std::vector<uint8_t>& data);
    
    // Извлечение SNI
    bool extract_sni(const ClientHello& hello, std::string& sni);
    
private:
    bool parse_extensions(const uint8_t* data, size_t len, 
                         std::map<uint16_t, std::vector<uint8_t>>& extensions);
};

// QUIC парсер (для HTTP/3)
class QUICParser {
public:
    QUICParser();
    
    struct Packet {
        uint8_t type;
        uint32_t version;
        std::vector<uint8_t> connection_id;
        std::vector<uint8_t> payload;
    };
    
    bool parse_packet(const uint8_t* data, size_t len, Packet& pkt);
    bool is_initial_packet(const Packet& pkt) const;
    
private:
    bool parse_long_header(const uint8_t* data, size_t len, Packet& pkt);
    bool parse_short_header(const uint8_t* data, size_t len, Packet& pkt);
};

#endif // SUPREME_BYPASS_PROTOCOLS_HPP