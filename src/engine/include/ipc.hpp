#ifndef SUPREME_BYPASS_IPC_HPP
#define SUPREME_BYPASS_IPC_HPP

#include <windows.h>
#include <string>
#include <thread>
#include <atomic>
#include <functional>
#include <mutex>
#include <queue>
#include <vector>
#include <cstdint>

// Типы сообщений
enum class MessageType : uint32_t {
    // От Node.js к движку
    CMD_START = 0x0001,
    CMD_STOP = 0x0002,
    CMD_SET_STRATEGY = 0x0003,
    CMD_GET_STATS = 0x0004,
    CMD_SET_PARAM = 0x0005,
    CMD_PING = 0x0006,
    CMD_SHUTDOWN = 0x0007,
    
    // От движка к Node.js
    EVENT_STARTED = 0x1001,
    EVENT_STOPPED = 0x1002,
    EVENT_ERROR = 0x1003,
    EVENT_STATS = 0x1004,
    EVENT_LOG = 0x1005,
    EVENT_PACKET = 0x1006,
    EVENT_STRATEGY_CHANGED = 0x1007,
    
    // Ответы
    RESPONSE_SUCCESS = 0x2001,
    RESPONSE_ERROR = 0x2002,
    RESPONSE_STATS = 0x2003,
    RESPONSE_PONG = 0x2004
};

// Структура для статистики (должна совпадать с TypeScript интерфейсом)
struct IPCStats {
    uint64_t total_packets;
    uint64_t modified_packets;
    uint64_t dropped_packets;
    uint64_t bytes_processed;
    uint64_t packets_per_second;
    uint64_t bytes_per_second;
    uint64_t uptime_ms;
    uint8_t active_strategy;
    uint8_t cpu_usage;
    uint64_t memory_usage;
    uint32_t active_connections;
};

// Максимальный размер сообщения
constexpr size_t MAX_MESSAGE_SIZE = 4096;
constexpr size_t MAX_STRING_SIZE = 256;

// Структура сообщения (фиксированный размер для простоты)
#pragma pack(push, 1)
struct IPCMessage {
    MessageType type;                    // Тип сообщения
    uint32_t sequence;                    // Номер сообщения
    uint32_t timestamp;                    // Временная метка
    uint32_t data_size;                    // Размер данных
    
    union {
        struct {
            char strategy[MAX_STRING_SIZE];
            char provider[MAX_STRING_SIZE];
        } start;
        
        struct {
            char name[MAX_STRING_SIZE];
            char value[MAX_STRING_SIZE];
        } parameter;
        
        struct {
            uint32_t code;
            char message[MAX_STRING_SIZE];
        } error;
        
        struct {
            char text[MAX_STRING_SIZE];
            uint8_t level;  // 0=debug, 1=info, 2=warn, 3=error
        } log;
        
        struct {
            uint32_t strategy_type;
            char strategy_name[MAX_STRING_SIZE];
        } strategy;
        
        IPCStats stats;
        
        uint8_t raw_data[MAX_MESSAGE_SIZE - sizeof(MessageType) - 
                         3 * sizeof(uint32_t) - MAX_STRING_SIZE * 2];
    } data;
};
#pragma pack(pop)

// Callback типы
using MessageCallback = std::function<void(const IPCMessage&)>;
using StartCallback = std::function<void(const std::string& strategy, 
                                         const std::string& provider)>;
using StopCallback = std::function<void()>;
using StatsCallback = std::function<void(const IPCStats&)>;
using LogCallback = std::function<void(const std::string& text, int level)>;
using ErrorCallback = std::function<void(int code, const std::string& message)>;

// Класс для IPC
class IPC {
public:
    IPC();
    ~IPC();
    
    // Запрет копирования
    IPC(const IPC&) = delete;
    IPC& operator=(const IPC&) = delete;
    
    // Управление
    bool initialize();
    void shutdown();
    bool is_initialized() const { return m_initialized; }
    
    // Запуск/остановка обработки
    bool start();
    void stop();
    bool is_running() const { return m_running; }
    
    // Отправка сообщений
    bool send_message(const IPCMessage& msg);
    bool send_start_event(const std::string& strategy, const std::string& provider);
    bool send_stop_event();
    bool send_stats(const IPCStats& stats);
    bool send_log(const std::string& text, int level = 1);
    bool send_error(int code, const std::string& message);
    bool send_packet_info(const std::vector<uint8_t>& packet);
    
    // Регистрация callback'ов
    void on_message(MessageCallback callback) { m_message_callback = callback; }
    void on_start(StartCallback callback) { m_start_callback = callback; }
    void on_stop(StopCallback callback) { m_stop_callback = callback; }
    void on_stats_request(std::function<IPCStats()> callback) { 
        m_stats_callback = callback; 
    }
    void on_parameter_change(std::function<void(const std::string&, 
                                                 const std::string&)> callback) {
        m_param_callback = callback;
    }
    
    // Получение статистики
    IPCStats get_stats() const;
    void update_stats(const IPCStats& stats);
    
    // Очередь сообщений
    size_t queue_size() const;
    bool wait_for_message(int timeout_ms = 1000);

private:
    std::atomic<bool> m_initialized;
    std::atomic<bool> m_running;
    
    // Потоки
    std::unique_ptr<std::thread> m_read_thread;
    std::unique_ptr<std::thread> m_write_thread;
    
    // Хендлы
    HANDLE m_stdin_read;
    HANDLE m_stdout_write;
    
    // Очередь сообщений
    mutable std::mutex m_queue_mutex;
    std::condition_variable m_queue_cv;
    std::queue<IPCMessage> m_message_queue;
    std::atomic<size_t> m_max_queue_size;
    
    // Callback'и
    MessageCallback m_message_callback;
    StartCallback m_start_callback;
    StopCallback m_stop_callback;
    std::function<IPCStats()> m_stats_callback;
    std::function<void(const std::string&, const std::string&)> m_param_callback;
    
    // Статистика
    IPCStats m_stats;
    mutable std::mutex m_stats_mutex;
    std::chrono::steady_clock::time_point m_start_time;
    
    // Счетчик сообщений
    std::atomic<uint32_t> m_sequence_counter;
    
    // Внутренние методы
    void read_thread_func();
    void write_thread_func();
    bool read_message(IPCMessage& msg);
    bool write_message(const IPCMessage& msg);
    void handle_command(const IPCMessage& cmd);
    
    // Обработка конкретных команд
    void handle_start(const IPCMessage& msg);
    void handle_stop();
    void handle_set_strategy(const IPCMessage& msg);
    void handle_get_stats();
    void handle_set_param(const IPCMessage& msg);
    void handle_ping();
    
    // Вспомогательные методы
    uint32_t get_sequence();
    void update_timestamp(IPCMessage& msg);
    bool is_message_valid(const IPCMessage& msg) const;
};

#endif // SUPREME_BYPASS_IPC_HPP