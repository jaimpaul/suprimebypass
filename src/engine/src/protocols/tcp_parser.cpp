#include "../../include/protocols.hpp"
#include <cstring>

// TCP парсер
TCPParser::TCPParser() {}

// Разбор TCP опций
bool TCPParser::parse_options(const uint8_t* data, size_t len,
                              std::vector<TCPOption>& options) {
    size_t offset = 0;
    
    while (offset < len) {
        if (offset + 1 > len) break;
        
        TCPOption opt;
        opt.kind = data[offset];
        
        if (opt.kind == 0) {  // End of options
            break;
        }
        
        if (opt.kind == 1) {  // No operation
            opt.length = 1;
            options.push_back(opt);
            offset += 1;
            continue;
        }
        
        if (offset + 1 > len) break;
        opt.length = data[offset + 1];
        
        if (opt.length < 2 || offset + opt.length > len) break;
        
        if (opt.length > 2) {
            opt.data.assign(data + offset + 2, data + offset + opt.length);
        }
        
        options.push_back(opt);
        offset += opt.length;
    }
    
    return true;
}

// Создание TCP опции
std::vector<uint8_t> TCPParser::create_option(uint8_t kind, 
                                               const std::vector<uint8_t>& data) {
    std::vector<uint8_t> opt;
    opt.push_back(kind);
    
    if (kind == 0 || kind == 1) {
        return opt;  // Без длины
    }
    
    uint8_t length = 2 + data.size();
    opt.push_back(length);
    opt.insert(opt.end(), data.begin(), data.end());
    
    return opt;
}

// Проверка флагов TCP
bool TCPParser::is_syn(const tcp_header* tcp) {
    return (ntohs(tcp->data_offset_flags) & 0x0200) != 0;
}

bool TCPParser::is_ack(const tcp_header* tcp) {
    return (ntohs(tcp->data_offset_flags) & 0x1000) != 0;
}

bool TCPParser::is_fin(const tcp_header* tcp) {
    return (ntohs(tcp->data_offset_flags) & 0x0100) != 0;
}

bool TCPParser::is_rst(const tcp_header* tcp) {
    return (ntohs(tcp->data_offset_flags) & 0x0400) != 0;
}

bool TCPParser::is_psh(const tcp_header* tcp) {
    return (ntohs(tcp->data_offset_flags) & 0x0800) != 0;
}

bool TCPParser::is_urg(const tcp_header* tcp) {
    return (ntohs(tcp->data_offset_flags) & 0x2000) != 0;
}

// Расчет SEQ и ACK
uint32_t TCPParser::next_seq(uint32_t seq, size_t data_len) {
    return seq + data_len;
}

bool TCPParser::seq_lt(uint32_t seq1, uint32_t seq2) {
    return (int32_t)(seq1 - seq2) < 0;
}

bool TCPParser::seq_leq(uint32_t seq1, uint32_t seq2) {
    return (int32_t)(seq1 - seq2) <= 0;
}

bool TCPParser::seq_gt(uint32_t seq1, uint32_t seq2) {
    return (int32_t)(seq1 - seq2) > 0;
}

bool TCPParser::seq_geq(uint32_t seq1, uint32_t seq2) {
    return (int32_t)(seq1 - seq2) >= 0;
}

// Состояние TCP соединения
TCPState::TCPState()
    : state(CLOSED)
    , snd_una(0)
    , snd_nxt(0)
    , snd_wnd(0)
    , rcv_nxt(0)
    , rcv_wnd(0)
    , iss(0)
    , irs(0) {
}

void TCPState::update(const PacketPtr& packet) {
    if (!packet->is_tcp()) return;
    
    const tcp_header* tcp = packet->tcp_header();
    uint32_t seq = ntohl(tcp->seq_num);
    uint32_t ack = ntohl(tcp->ack_num);
    size_t data_len = packet->payload_length();
    
    bool syn = TCPParser::is_syn(tcp);
    bool fin = TCPParser::is_fin(tcp);
    bool rst = TCPParser::is_rst(tcp);
    
    // Машина состояний TCP
    switch (state) {
        case CLOSED:
            if (syn) {
                state = SYN_RCVD;
                irs = seq;
                rcv_nxt = seq + 1;
            }
            break;
            
        case LISTEN:
            if (syn) {
                state = SYN_RCVD;
                irs = seq;
                rcv_nxt = seq + 1;
            }
            break;
            
        case SYN_SENT:
            if (syn && ack) {
                state = ESTABLISHED;
                snd_una = ack;
                snd_nxt = seq + 1;
                irs = seq;
                rcv_nxt = seq + 1;
            } else if (syn) {
                state = SYN_RCVD;
                irs = seq;
                rcv_nxt = seq + 1;
            }
            break;
            
        case SYN_RCVD:
            if (ack) {
                if (ack > snd_una) {
                    state = ESTABLISHED;
                    snd_una = ack;
                }
            }
            break;
            
        case ESTABLISHED:
            if (fin) {
                state = FIN_WAIT_1;
            } else if (rst) {
                state = CLOSED;
            } else if (data_len > 0) {
                rcv_nxt = seq + data_len;
            }
            break;
            
        case FIN_WAIT_1:
            if (fin) {
                state = FIN_WAIT_2;
            } else if (ack && ack > snd_una) {
                state = FIN_WAIT_2;
            }
            break;
            
        case FIN_WAIT_2:
            if (fin) {
                state = TIME_WAIT;
            }
            break;
            
        case TIME_WAIT:
            // Таймаут
            break;
    }
    
    last_update = std::chrono::steady_clock::now();
}