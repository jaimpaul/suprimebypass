#ifndef SUPREME_BYPASS_STRATEGY_BASE_HPP
#define SUPREME_BYPASS_STRATEGY_BASE_HPP

#include "../../include/strategies.hpp"
#include "../../include/modifiers.hpp"
#include <memory>
#include <map>
#include <vector>
#include <string>
#include <chrono>
#include <random>

// Базовый класс для всех стратегий с общей функциональностью
class StrategyBase : public Strategy {
public:
    StrategyBase();
    virtual ~StrategyBase() = default;
    
    // Основные методы стратегии
    virtual ProcessingResult process_packet(PacketPtr packet) override = 0;
    virtual StrategyType type() const override = 0;
    virtual const char* name() const override = 0;
    virtual const char* description() const override = 0;
    
    // Управление параметрами
    virtual bool set_parameter(const std::string& name, const std::string& value) override;
    virtual std::map<std::string, std::string> get_parameters() const override;
    
    // Инициализация и очистка
    virtual bool initialize() override;
    virtual void shutdown() override;
    virtual void reset() override;
    
    // Совместимость с провайдерами
    virtual bool is_compatible_with(const std::string& provider) const override;
    virtual std::map<std::string, std::string> get_recommended_params(
        const std::string& provider) const override;

protected:
    // Общие параметры для всех стратегий
    struct CommonParams {
        bool enabled = true;
        uint32_t priority = 0;
        std::vector<uint16_t> target_ports = {80, 443, 8080, 8443};
        std::vector<std::string> target_domains;
        bool debug_mode = false;
        size_t max_connections = 10000;
        uint32_t stats_interval_ms = 1000;
    };
    
    CommonParams m_common_params;
    
    // Состояние соединений
    struct ConnectionState {
        uint64_t id;
        uint32_t packets_seen;
        uint32_t bytes_sent;
        uint32_t bytes_received;
        std::chrono::steady_clock::time_point first_seen;
        std::chrono::steady_clock::time_point last_seen;
        bool handshake_complete;
        std::map<std::string, std::string> metadata;
    };
    
    std::map<uint64_t, ConnectionState> m_connections;
    
    // Вспомогательные методы
    bool is_target_port(uint16_t port) const;
    bool is_target_domain(const std::string& domain) const;
    uint64_t get_connection_id(PacketPtr packet) const;
    ConnectionState& get_connection_state(uint64_t conn_id);
    void cleanup_old_connections();
    void update_connection_stats(uint64_t conn_id, PacketPtr packet);
    
    // Генерация случайных чисел
    std::mt19937_64 m_rng;
    
    // Статистика стратегии
    StrategyStats m_stats;
    
    // Время
    std::chrono::steady_clock::time_point m_start_time;
};

// ============================================================================
// ALT1: Фрагментация + изменение регистра
// ============================================================================

class ALT1Strategy : public StrategyBase {
public:
    ALT1Strategy();
    
    ProcessingResult process_packet(PacketPtr packet) override;
    StrategyType type() const override { return StrategyType::ALT1_SPLIT; }
    const char* name() const override { return "ALT1 - Split + Case"; }
    const char* description() const override;
    
    bool set_parameter(const std::string& name, const std::string& value) override;
    std::map<std::string, std::string> get_parameters() const override;
    
    bool is_compatible_with(const std::string& provider) const override;

private:
    struct ALT1Params {
        size_t fragment_size = 40;
        bool modify_host_case = true;
        bool split_first_packet_only = true;
        bool apply_to_http = true;
        bool apply_to_https = false;
        std::vector<std::string> additional_headers;
    };
    
    ALT1Params m_params;
    std::unique_ptr<FragmentationModifier> m_fragmenter;
    std::unique_ptr<HeaderCaseModifier> m_case_modifier;
};

// ============================================================================
// ALT2: TTL модификация
// ============================================================================

class ALT2Strategy : public StrategyBase {
public:
    ALT2Strategy();
    
    ProcessingResult process_packet(PacketPtr packet) override;
    StrategyType type() const override { return StrategyType::ALT2_TTL; }
    const char* name() const override { return "ALT2 - TTL Modification"; }
    const char* description() const override;
    
    bool set_parameter(const std::string& name, const std::string& value) override;
    std::map<std::string, std::string> get_parameters() const override;
    
    bool is_compatible_with(const std::string& provider) const override;

private:
    struct ALT2Params {
        TTLModifier::Mode ttl_mode = TTLModifier::Mode::SET_FIXED;
        uint8_t ttl_value = 3;
        TTLModifier::Scope scope = TTLModifier::Scope::FIRST_PACKET_ONLY;
        bool apply_to_all_ports = false;
    };
    
    ALT2Params m_params;
    std::unique_ptr<TTLModifier> m_ttl_modifier;
};

// ============================================================================
// ALT3: Фейковые сегменты
// ============================================================================

class ALT3Strategy : public StrategyBase {
public:
    ALT3Strategy();
    
    ProcessingResult process_packet(PacketPtr packet) override;
    StrategyType type() const override { return StrategyType::ALT3_FAKE; }
    const char* name() const override { return "ALT3 - Fake Segments"; }
    const char* description() const override;
    
    bool set_parameter(const std::string& name, const std::string& value) override;
    std::map<std::string, std::string> get_parameters() const override;
    
    bool is_compatible_with(const std::string& provider) const override;

private:
    struct ALT3Params {
        size_t fake_size = 32;
        int fake_count = 2;
        FakeSegmentModifier::FakeType fake_type = 
            FakeSegmentModifier::FakeType::MULTI_DISORDER;
        bool vary_size = true;
        uint32_t seq_offset = 1000;
    };
    
    ALT3Params m_params;
    std::unique_ptr<FakeSegmentModifier> m_fake_modifier;
};

// ============================================================================
// ALT4: Агрессивная (комбинированная)
// ============================================================================

class ALT4Strategy : public StrategyBase {
public:
    ALT4Strategy();
    
    ProcessingResult process_packet(PacketPtr packet) override;
    StrategyType type() const override { return StrategyType::ALT4_AGGRESSIVE; }
    const char* name() const override { return "ALT4 - Aggressive"; }
    const char* description() const override;
    
    bool set_parameter(const std::string& name, const std::string& value) override;
    std::map<std::string, std::string> get_parameters() const override;
    
    bool is_compatible_with(const std::string& provider) const override;

private:
    struct ALT4Params {
        bool use_fragmentation = true;
        bool use_ttl = true;
        bool use_fake = true;
        bool use_case_mod = true;
        size_t fragment_size = 32;
        uint8_t ttl_value = 2;
        int fake_count = 3;
        size_t fake_size = 24;
        bool randomize_order = true;
    };
    
    ALT4Params m_params;
    std::unique_ptr<CompositeModifier> m_composite;
};

// ============================================================================
// ALT5: TLS обфускация
// ============================================================================

class ALT5Strategy : public StrategyBase {
public:
    ALT5Strategy();
    
    ProcessingResult process_packet(PacketPtr packet) override;
    StrategyType type() const override { return StrategyType::ALT5_TLS; }
    const char* name() const override { return "ALT5 - TLS Obfuscation"; }
    const char* description() const override;
    
    bool set_parameter(const std::string& name, const std::string& value) override;
    std::map<std::string, std::string> get_parameters() const override;
    
    bool is_compatible_with(const std::string& provider) const override;

private:
    struct ALT5Params {
        bool obfuscate_sni = true;
        bool split_records = true;
        bool add_padding = true;
        bool randomize_extensions = true;
        size_t max_record_size = 256;
        size_t padding_size = 128;
    };
    
    ALT5Params m_params;
    std::unique_ptr<ObfuscationModifier> m_tls_modifier;
};

// ============================================================================
// Фабрика стратегий
// ============================================================================

class StrategyFactory {
public:
    static std::unique_ptr<StrategyBase> create_strategy(StrategyType type);
    static std::vector<StrategyType> get_available_strategies();
    static std::string get_strategy_name(StrategyType type);
    static std::string get_strategy_description(StrategyType type);
    static std::map<std::string, std::string> get_default_params(StrategyType type);
};

#endif // SUPREME_BYPASS_STRATEGY_BASE_HPP