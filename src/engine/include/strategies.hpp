#ifndef SUPREME_BYPASS_STRATEGIES_HPP
#define SUPREME_BYPASS_STRATEGIES_HPP

#include "packet.hpp"
#include "modifiers.hpp"
#include <vector>
#include <memory>
#include <string>
#include <map>
#include <functional>

// Тип стратегии
enum class StrategyType {
    ALT1_SPLIT,           // Фрагментация + регистр
    ALT2_TTL,             // TTL модификация
    ALT3_FAKE,            // Фейковые сегменты
    ALT4_AGGRESSIVE,      // Комбинированная
    ALT5_TLS,             // TLS обфускация
    CUSTOM                // Пользовательская
};

// Результат обработки пакета
struct ProcessingResult {
    bool modified;                     // Был ли пакет изменен
    std::vector<PacketPtr> packets;    // Результирующие пакеты (если несколько)
    uint64_t processing_time_ns;       // Время обработки в наносекундах
    std::string description;           // Описание изменений
};

// Статистика по стратегии
struct StrategyStats {
    uint64_t total_packets;            // Всего обработано пакетов
    uint64_t modified_packets;          // Изменено пакетов
    uint64_t dropped_packets;           // Отброшено пакетов
    uint64_t fragmented_packets;        // Фрагментировано пакетов
    uint64_t total_processing_time_ns;  // Общее время обработки
    
    std::map<std::string, uint64_t> custom_stats;  // Специфичные для стратегии
    
    void reset() {
        total_packets = 0;
        modified_packets = 0;
        dropped_packets = 0;
        fragmented_packets = 0;
        total_processing_time_ns = 0;
        custom_stats.clear();
    }
    
    StrategyStats operator+(const StrategyStats& other) const {
        StrategyStats result = *this;
        result.total_packets += other.total_packets;
        result.modified_packets += other.modified_packets;
        result.dropped_packets += other.dropped_packets;
        result.fragmented_packets += other.fragmented_packets;
        result.total_processing_time_ns += other.total_processing_time_ns;
        
        // Объединяем custom_stats
        for (const auto& [key, value] : other.custom_stats) {
            result.custom_stats[key] += value;
        }
        
        return result;
    }
};

// Базовый класс для всех стратегий
class Strategy {
public:
    virtual ~Strategy() = default;
    
    // Основной метод обработки пакета
    virtual ProcessingResult process_packet(PacketPtr packet) = 0;
    
    // Информация о стратегии
    virtual StrategyType type() const = 0;
    virtual const char* name() const = 0;
    virtual const char* description() const = 0;
    virtual uint32_t version() const { return 1; }
    
    // Параметры стратегии
    virtual bool set_parameter(const std::string& name, const std::string& value) = 0;
    virtual std::map<std::string, std::string> get_parameters() const = 0;
    
    // Инициализация и очистка
    virtual bool initialize() { return true; }
    virtual void shutdown() {}
    
    // Сброс состояния
    virtual void reset() { m_stats.reset(); }
    
    // Статистика
    virtual StrategyStats get_stats() const { return m_stats; }
    
    // Совместимость с провайдерами
    virtual bool is_compatible_with(const std::string& provider) const {
        return true;  // По умолчанию совместима со всеми
    }
    
    // Рекомендуемые настройки для провайдера
    virtual std::map<std::string, std::string> get_recommended_params(
        const std::string& provider) const {
        return {};  // Пустой по умолчанию
    }
    
protected:
    StrategyStats m_stats;
    std::chrono::steady_clock::time_point m_start_time;
    
    // Вспомогательные методы для замера времени
    void start_timer() { m_start_time = std::chrono::steady_clock::now(); }
    uint64_t stop_timer() {
        auto end = std::chrono::steady_clock::now();
        return std::chrono::duration_cast<std::chrono::nanoseconds>(
            end - m_start_time).count();
    }
};

// ALT1: Фрагментация + изменение регистра
class StrategyALT1 : public Strategy {
public:
    StrategyALT1();
    
    ProcessingResult process_packet(PacketPtr packet) override;
    StrategyType type() const override { return StrategyType::ALT1_SPLIT; }
    const char* name() const override { return "ALT1 - Split + Case"; }
    const char* description() const override;
    
    bool set_parameter(const std::string& name, const std::string& value) override;
    std::map<std::string, std::string> get_parameters() const override;
    
    bool is_compatible_with(const std::string& provider) const override;
    
private:
    // Параметры
    size_t m_fragment_size;
    bool m_modify_host_case;
    bool m_split_first_packet_only;
    std::vector<std::string> m_target_domains;
    
    // Модификаторы
    std::unique_ptr<FragmentationModifier> m_fragmenter;
    std::unique_ptr<HeaderCaseModifier> m_case_modifier;
    
    // Состояние соединений
    struct ConnectionState {
        bool first_packet_processed;
        std::chrono::steady_clock::time_point first_packet_time;
    };
    
    std::map<uint64_t, ConnectionState> m_connections;
    
    bool is_target_domain(const std::string& host);
};

// ALT2: TTL модификация
class StrategyALT2 : public Strategy {
public:
    StrategyALT2();
    
    ProcessingResult process_packet(PacketPtr packet) override;
    StrategyType type() const override { return StrategyType::ALT2_TTL; }
    const char* name() const override { return "ALT2 - TTL Modification"; }
    const char* description() const override;
    
    bool set_parameter(const std::string& name, const std::string& value) override;
    std::map<std::string, std::string> get_parameters() const override;
    
    bool is_compatible_with(const std::string& provider) const override;
    
private:
    // Параметры
    TTLModifier::Strategy m_ttl_strategy;
    uint8_t m_ttl_value;
    bool m_apply_to_all;
    std::vector<uint16_t> m_target_ports;
    
    // Модификатор
    std::unique_ptr<TTLModifier> m_ttl_modifier;
    
    // Статистика
    uint64_t m_packets_with_low_ttl;
};

// ALT3: Фейковые сегменты
class StrategyALT3 : public Strategy {
public:
    StrategyALT3();
    
    ProcessingResult process_packet(PacketPtr packet) override;
    StrategyType type() const override { return StrategyType::ALT3_FAKE; }
    const char* name() const override { return "ALT3 - Fake Segments"; }
    const char* description() const override;
    
    bool set_parameter(const std::string& name, const std::string& value) override;
    std::map<std::string, std::string> get_parameters() const override;
    
    bool is_compatible_with(const std::string& provider) const override;
    
private:
    // Параметры
    FakeSegmentModifier::FakeType m_fake_type;
    size_t m_fake_size;
    int m_fake_count;
    bool m_multidisorder;
    
    // Модификатор
    std::unique_ptr<FakeSegmentModifier> m_fake_modifier;
    
    // Генерация фейковых данных
    std::vector<uint8_t> generate_fake_tcp_options();
    std::vector<uint8_t> generate_fake_tls_record();
};

// ALT4: Агрессивная (комбинированная)
class StrategyALT4 : public Strategy {
public:
    StrategyALT4();
    
    ProcessingResult process_packet(PacketPtr packet) override;
    StrategyType type() const override { return StrategyType::ALT4_AGGRESSIVE; }
    const char* name() const override { return "ALT4 - Aggressive"; }
    const char* description() const override;
    
    bool set_parameter(const std::string& name, const std::string& value) override;
    std::map<std::string, std::string> get_parameters() const override;
    
    bool is_compatible_with(const std::string& provider) const override;
    
private:
    // Комбинированный модификатор
    std::unique_ptr<CompositeModifier> m_composite;
    
    // Порядок применения модификаторов
    std::vector<std::string> m_modifier_order;
    
    // Адаптивные настройки
    bool m_adapt_to_network;
    uint32_t m_adaptation_interval_ms;
    
    void adapt_parameters();
};

// ALT5: TLS обфускация
class StrategyALT5 : public Strategy {
public:
    StrategyALT5();
    
    ProcessingResult process_packet(PacketPtr packet) override;
    StrategyType type() const override { return StrategyType::ALT5_TLS; }
    const char* name() const override { return "ALT5 - TLS Obfuscation"; }
    const char* description() const override;
    
    bool set_parameter(const std::string& name, const std::string& value) override;
    std::map<std::string, std::string> get_parameters() const override;
    
    bool is_compatible_with(const std::string& provider) const override;
    
private:
    // Параметры
    bool m_obfuscate_sni;
    bool m_split_tls_records;
    bool m_add_fake_records;
    size_t m_max_record_size;
    
    // Модификатор
    std::unique_ptr<ObfuscationModifier> m_tls_modifier;
    
    // Состояние TLS сессий
    struct TLSSession {
        bool client_hello_seen;
        std::vector<uint8_t> session_id;
        std::chrono::steady_clock::time_point last_activity;
    };
    
    std::map<uint64_t, TLSSession> m_tls_sessions;
};

// Менеджер стратегий
class StrategyManager {
public:
    StrategyManager();
    
    // Управление стратегиями
    bool set_active_strategy(StrategyType type);
    bool set_active_strategy(const std::string& name);
    Strategy* get_active_strategy() { return m_active_strategy.get(); }
    
    // Обработка пакета текущей стратегией
    ProcessingResult process_packet(PacketPtr packet);
    
    // Список доступных стратегий
    std::vector<std::string> get_available_strategies() const;
    
    // Информация о стратегии
    std::string get_strategy_info(StrategyType type) const;
    
    // Статистика по всем стратегиям
    std::map<StrategyType, StrategyStats> get_all_stats() const;
    
    // Загрузка/сохранение конфигурации
    bool load_config(const std::string& filename);
    bool save_config(const std::string& filename);
    
    // Автоматический выбор стратегии под провайдера
    StrategyType auto_select_strategy(const std::string& provider);
    
private:
    std::map<StrategyType, std::unique_ptr<Strategy>> m_strategies;
    std::unique_ptr<Strategy> m_active_strategy;
    StrategyType m_active_type;
    
    // Фабрика стратегий
    void register_all_strategies();
    
    // Рекомендации по провайдерам
    std::map<std::string, StrategyType> m_provider_recommendations;
};

#endif // SUPREME_BYPASS_STRATEGIES_HPP