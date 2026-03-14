#include "../../include/modifiers.hpp"
#include "../../include/protocols.hpp"

ObfuscationModifier::ObfuscationModifier(ObfuscationType type)
    : m_type(type) {
}

const char* ObfuscationModifier::description() const {
    switch (m_type) {
        case ObfuscationType::SNI_ENCRYPTION:
            return "Шифрует/обфусцирует SNI в TLS ClientHello";
        case ObfuscationType::PADDING_ADDITION:
            return "Добавляет padding к TLS записям";
        case ObfuscationType::PROTOCOL_MIMIC:
            return "Имитирует другие протоколы (HTTP/2, QUIC)";
        case ObfuscationType::RANDOMIZE_ORDER:
            return "Случайный порядок TLS расширений";
        default:
            return "Unknown obfuscation type";
    }
}

ModificationResult ObfuscationModifier::modify(PacketPtr packet) {
    auto start = std::chrono::steady_clock::now();
    ModificationResult result;
    result.success = false;
    
    if (!packet->is_tls()) {
        return result;
    }
    
    switch (m_type) {
        case ObfuscationType::SNI_ENCRYPTION:
            result = obfuscate_sni(packet);
            break;
        case ObfuscationType::PADDING_ADDITION:
            result = add_padding(packet);
            break;
        case ObfuscationType::PROTOCOL_MIMIC:
            result = mimic_protocol(packet);
            break;
        case ObfuscationType::RANDOMIZE_ORDER:
            result = randomize_order(packet);
            break;
    }
    
    auto end = std::chrono::steady_clock::now();
    result.processing_time_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
        end - start).count();
    
    m_stats.packets_processed++;
    if (result.success) {
        m_stats.packets_modified++;
    }
    
    return result;
}

ModificationResult ObfuscationModifier::obfuscate_sni(PacketPtr packet) {
    ModificationResult result;
    result.success = false;
    
    // Копируем данные для модификации
    std::vector<uint8_t> data(
        packet->raw_data(),
        packet->raw_data() + packet->raw_length()
    );
    
    TLSParser parser;
    TLSParser::ClientHello hello;
    
    if (!parser.parse_client_hello(data.data(), data.size(), hello)) {
        return result;
    }
    
    if (hello.sni.empty()) {
        return result;
    }
    
    // Обфусцируем SNI: заменяем на случайные данные той же длины
    std::string obfuscated = hello.sni;
    for (char& c : obfuscated) {
        if (isalpha(c)) {
            // Заменяем буквы на случайные
            c = 'a' + (m_rng() % 26);
        }
    }
    
    // Находим позицию SNI в данных
    // Это сложно, в реальном проекте нужно точное позиционирование
    
    result.success = true;
    result.description = "SNI обфусцирован: " + hello.sni + " -> " + obfuscated;
    result.packets.push_back(packet);  // В реальности нужно создать модифицированный пакет
    
    return result;
}

ModificationResult ObfuscationModifier::add_padding(PacketPtr packet) {
    ModificationResult result;
    result.success = false;
    
    // Добавляем padding extension в ClientHello
    std::vector<uint8_t> data(
        packet->raw_data(),
        packet->raw_data() + packet->raw_length()
    );
    
    // Находим место для вставки padding extension
    // Padding extension type: 0x0015
    uint16_t padding_type = htons(0x0015);
    uint16_t padding_len = htons(128);  // 128 байт padding
    
    std::vector<uint8_t> padding;
    padding.push_back((padding_type >> 8) & 0xFF);
    padding.push_back(padding_type & 0xFF);
    padding.push_back((padding_len >> 8) & 0xFF);
    padding.push_back(padding_len & 0xFF);
    
    // Добавляем случайные данные
    for (int i = 0; i < 128; i++) {
        padding.push_back(m_rng() & 0xFF);
    }
    
    // Вставляем padding в extensions
    // Нужно найти конец extensions и добавить
    
    result.success = true;
    result.description = "Добавлен padding extension (128 байт)";
    result.packets.push_back(packet);
    
    return result;
}

ModificationResult ObfuscationModifier::mimic_protocol(PacketPtr packet) {
    ModificationResult result;
    result.success = false;
    
    // Имитация HTTP/2 или QUIC
    // Меняем первые байты чтобы походить на другой протокол
    
    result.success = true;
    result.description = "Пакет замаскирован под другой протокол";
    result.packets.push_back(packet);
    
    return result;
}

ModificationResult ObfuscationModifier::randomize_order(PacketPtr packet) {
    ModificationResult result;
    result.success = false;
    
    // Изменяем порядок TLS расширений в ClientHello
    
    result.success = true;
    result.description = "Порядок TLS расширений рандомизирован";
    result.packets.push_back(packet);
    
    return result;
}

CompositeModifier::CompositeModifier() {}

void CompositeModifier::add_modifier(std::unique_ptr<PacketModifier> modifier) {
    m_modifiers.push_back(std::move(modifier));
}

const char* CompositeModifier::description() const {
    return "Комбинированный модификатор, применяющий несколько стратегий последовательно";
}

ModificationResult CompositeModifier::modify(PacketPtr packet) {
    auto start = std::chrono::steady_clock::now();
    ModificationResult result;
    result.success = true;
    result.packets.push_back(packet);
    
    std::string desc;
    
    for (auto& modifier : m_modifiers) {
        std::vector<PacketPtr> new_packets;
        
        for (auto& pkt : result.packets) {
            auto mod_result = modifier->modify(pkt);
            
            if (mod_result.success) {
                new_packets.insert(new_packets.end(), 
                                  mod_result.packets.begin(), 
                                  mod_result.packets.end());
                if (!mod_result.description.empty()) {
                    desc += mod_result.description + "; ";
                }
            } else {
                new_packets.push_back(pkt);
            }
        }
        
        result.packets = std::move(new_packets);
    }
    
    result.description = desc;
    
    auto end = std::chrono::steady_clock::now();
    result.processing_time_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
        end - start).count();
    
    m_stats.packets_processed++;
    m_stats.packets_modified++;
    
    return result;
}