#ifndef SUPREME_BYPASS_WIN_DIVERT_WRAPPER_HPP
#define SUPREME_BYPASS_WIN_DIVERT_WRAPPER_HPP

#include <windows.h>
#include <windivert.h>
#include <string>
#include <functional>
#include <thread>
#include <atomic>
#include <vector>
#include <queue>
#include <mutex>
#include <condition_variable>

// Статистика WinDivert
struct WinDivertStats {
    uint64_t packets_received;      // Получено пакетов
    uint64_t packets_sent;          // Отправлено пакетов
    uint64_t packets_dropped;       // Отброшено пакетов
    uint64_t bytes_received;        // Получено байт
    uint64_t bytes_sent;            // Отправлено байт
    
    uint64_t receive_errors;        // Ошибки при получении
    uint64_t send_errors;           // Ошибки при отправке
    
    uint64_t queue_size;            // Размер очереди
    uint64_t processing_time_ms;    // Время обработки
    
    void reset() {
        packets_received = 0;
        packets_sent = 0;
        packets_dropped = 0;
        bytes_received = 0;
        bytes_sent = 0;
        receive_errors = 0;
        send_errors = 0;
        queue_size = 0;
        processing_time_ms = 0;
    }
};

// Класс для работы с WinDivert
class WinDivertWrapper {
public:
    // Тип для callback функции обработки пакетов
    using PacketCallback = std::function<bool(uint8_t* packet, size_t packet_len, 
                                              const WINDIVERT_ADDRESS* addr)>;
    
    // Конструктор/деструктор
    WinDivertWrapper();
    explicit WinDivertWrapper(const std::string& filter);
    ~WinDivertWrapper();
    
    // Запрет копирования
    WinDivertWrapper(const WinDivertWrapper&) = delete;
    WinDivertWrapper& operator=(const WinDivertWrapper&) = delete;
    
    // Управление
    bool start(const std::string& filter = "");
    void stop();
    bool is_running() const { return m_running; }
    
    // Настройка фильтра
    bool set_filter(const std::string& filter);
    std::string get_filter() const { return m_filter; }
    
    // Регистрация callback'а
    void set_packet_callback(PacketCallback callback) { m_callback = callback; }
    
    // Отправка пакета
    bool send_packet(const uint8_t* packet, size_t packet_len, 
                     const WINDIVERT_ADDRESS* addr);
    
    // Отправка нескольких пакетов
    bool send_packets(const std::vector<std::pair<std::vector<uint8_t>, 
                      WINDIVERT_ADDRESS>>& packets);
    
    // Получение статистики
    WinDivertStats get_stats() const { return m_stats; }
    void reset_stats() { m_stats.reset(); }
    
    // Установка параметров
    void set_queue_size(size_t size) { m_max_queue_size = size; }
    void set_timeout(uint32_t ms) { m_timeout_ms = ms; }
    void set_priority(uint8_t priority) { m_priority = priority; }
    
    // Получение информации
    std::string get_last_error() const { return m_last_error; }
    HANDLE get_handle() const { return m_handle; }
    
    // Очередь пакетов (для асинхронной обработки)
    size_t queue_size() const { 
        std::lock_guard<std::mutex> lock(m_queue_mutex);
        return m_packet_queue.size(); 
    }
    
    bool wait_for_packets(int timeout_ms = 1000);

private:
    HANDLE m_handle;                    // Хендл WinDivert
    std::string m_filter;               // Текущий фильтр
    std::atomic<bool> m_running;        // Флаг работы
    std::unique_ptr<std::thread> m_thread;  // Поток обработки
    PacketCallback m_callback;           // Callback функция
    
    // Очередь для асинхронной обработки
    struct QueuedPacket {
        std::vector<uint8_t> data;
        WINDIVERT_ADDRESS addr;
    };
    
    mutable std::mutex m_queue_mutex;
    std::condition_variable m_queue_cv;
    std::queue<QueuedPacket> m_packet_queue;
    size_t m_max_queue_size;
    
    // Параметры
    uint32_t m_timeout_ms;
    uint8_t m_priority;
    
    // Статистика
    mutable WinDivertStats m_stats;
    mutable std::mutex m_stats_mutex;
    
    // Ошибки
    std::string m_last_error;
    
    // Внутренние методы
    void worker_thread();
    bool process_packet(uint8_t* packet, size_t packet_len, 
                        const WINDIVERT_ADDRESS* addr);
    void update_stats(WinDivertStats& stats) const;
    void set_last_error(const std::string& error);
    
    // Вспомогательные методы
    bool is_filter_valid(const std::string& filter);
    std::string get_windivert_error(DWORD error_code);
};

// Утилиты для работы с WinDivert
namespace WinDivertUtils {
    // Создание стандартных фильтров
    std::string create_http_filter(bool outbound = true);
    std::string create_https_filter(bool outbound = true);
    std::string create_all_filter();
    
    // Разбор адреса
    std::string addr_to_string(const WINDIVERT_ADDRESS* addr);
    
    // Проверка доступности
    bool is_windivert_available();
    std::string get_windivert_version();
    
    // Логирование
    void log_packet(const uint8_t* packet, size_t len, 
                    const WINDIVERT_ADDRESS* addr, const std::string& prefix);
}

#endif // SUPREME_BYPASS_WIN_DIVERT_WRAPPER_HPP