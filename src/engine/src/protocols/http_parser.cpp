#include "../../include/protocols.hpp"
#include <cstring>
#include <cctype>
#include <algorithm>

HTTPParser::HTTPParser() {}

std::string HTTPParser::read_line(const uint8_t* data, size_t& pos, size_t len) {
    std::string line;
    
    while (pos < len) {
        if (data[pos] == '\r' && pos + 1 < len && data[pos + 1] == '\n') {
            pos += 2;  // Skip \r\n
            break;
        }
        line += static_cast<char>(data[pos]);
        pos++;
    }
    
    return line;
}

bool HTTPParser::parse_headers(const uint8_t* data, size_t& pos, size_t len,
                              std::map<std::string, std::string>& headers) {
    while (pos < len) {
        std::string line = read_line(data, pos, len);
        if (line.empty()) break;  // End of headers
        
        size_t colon = line.find(':');
        if (colon != std::string::npos) {
            std::string name = line.substr(0, colon);
            std::string value = line.substr(colon + 1);
            
            // Trim whitespace
            name.erase(0, name.find_first_not_of(" \t"));
            name.erase(name.find_last_not_of(" \t") + 1);
            value.erase(0, value.find_first_not_of(" \t"));
            value.erase(value.find_last_not_of(" \t") + 1);
            
            // Convert name to lowercase
            std::transform(name.begin(), name.end(), name.begin(), ::tolower);
            
            headers[name] = value;
        }
    }
    
    return true;
}

bool HTTPParser::parse_request(const uint8_t* data, size_t len, Request& req) {
    size_t pos = 0;
    
    // Parse request line
    std::string request_line = read_line(data, pos, len);
    
    // Split request line
    size_t space1 = request_line.find(' ');
    if (space1 == std::string::npos) return false;
    
    size_t space2 = request_line.find(' ', space1 + 1);
    if (space2 == std::string::npos) return false;
    
    req.method = request_line.substr(0, space1);
    req.path = request_line.substr(space1 + 1, space2 - space1 - 1);
    req.version = request_line.substr(space2 + 1);
    
    // Parse headers
    parse_headers(data, pos, len, req.headers);
    
    // Body (if any)
    if (pos < len) {
        req.body.assign(data + pos, data + len);
    }
    
    return true;
}

bool HTTPParser::parse_response(const uint8_t* data, size_t len, Response& resp) {
    size_t pos = 0;
    
    // Parse status line
    std::string status_line = read_line(data, pos, len);
    
    size_t space1 = status_line.find(' ');
    if (space1 == std::string::npos) return false;
    
    size_t space2 = status_line.find(' ', space1 + 1);
    
    resp.version = status_line.substr(0, space1);
    
    if (space2 != std::string::npos) {
        resp.status_code = std::stoi(status_line.substr(space1 + 1, space2 - space1 - 1));
        resp.status_text = status_line.substr(space2 + 1);
    } else {
        resp.status_code = std::stoi(status_line.substr(space1 + 1));
    }
    
    // Parse headers
    parse_headers(data, pos, len, resp.headers);
    
    // Body
    if (pos < len) {
        resp.body.assign(data + pos, data + len);
    }
    
    return true;
}

bool HTTPParser::modify_host_header(std::vector<uint8_t>& data, const std::string& new_host) {
    std::string str_data(data.begin(), data.end());
    
    size_t host_pos = str_data.find("\r\nHost:");
    if (host_pos == std::string::npos) {
        host_pos = str_data.find("\nHost:");
    }
    
    if (host_pos != std::string::npos) {
        size_t line_end = str_data.find("\r\n", host_pos + 2);
        if (line_end == std::string::npos) {
            line_end = str_data.find("\n", host_pos + 2);
        }
        
        if (line_end != std::string::npos) {
            std::string new_line = "\r\nHost: " + new_host;
            data.erase(data.begin() + host_pos, data.begin() + line_end);
            data.insert(data.begin() + host_pos, new_line.begin(), new_line.end());
            return true;
        }
    }
    
    return false;
}

bool HTTPParser::remove_header(std::vector<uint8_t>& data, const std::string& header_name) {
    std::string str_data(data.begin(), data.end());
    std::string search = "\r\n" + header_name + ":";
    
    size_t pos = str_data.find(search);
    if (pos != std::string::npos) {
        size_t line_end = str_data.find("\r\n", pos + 2);
        if (line_end != std::string::npos) {
            data.erase(data.begin() + pos + 2, data.begin() + line_end);
            return true;
        }
    }
    
    return false;
}

bool HTTPParser::add_header(std::vector<uint8_t>& data, const std::string& name, 
                           const std::string& value) {
    // Find end of headers
    std::string str_data(data.begin(), data.end());
    size_t headers_end = str_data.find("\r\n\r\n");
    
    if (headers_end != std::string::npos) {
        std::string new_header = "\r\n" + name + ": " + value;
        data.insert(data.begin() + headers_end, new_header.begin(), new_header.end());
        return true;
    }
    
    return false;
}

bool HTTPParser::Request::has_header(const std::string& name) const {
    std::string lower = name;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
    return headers.find(lower) != headers.end();
}

std::string HTTPParser::Request::get_header(const std::string& name) const {
    std::string lower = name;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
    auto it = headers.find(lower);
    return it != headers.end() ? it->second : "";
}