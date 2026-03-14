#include "../../include/win_divert_wrapper.hpp"
#include <iostream>
#include <iomanip>
#include <sstream>

WinDivertWrapper::WinDivertWrapper()
    : m_handle(INVALID_HANDLE_VALUE)
    , m_filter("false")
    , m_running(false)
    , m_max_queue_size(10000)
    , m_timeout_ms(1000)
    , m_priority(0) {
    reset_stats();
}

WinDivertWrapper::WinDivertWrapper(const std::string& filter)
    : m_handle(INVALID_HANDLE_VALUE)
    , m_filter(filter)
    , m_running(false)
    , m_max_queue_size(10000)
    , m_timeout_ms(1000)
    , m_priority(0) {
    reset_stats();
}

WinDivertWrapper::~WinDivertWrapper() {
    stop();
}

bool WinDivertWrapper::start(const std::string& filter) {
    if (m_running) {
        return true;
    }

    if (!filter.empty()) {
        m_filter = filter;
    }

    std::cout << "[WinDivert] Opening with filter: " << m_filter << std::endl;

    // Открываем WinDivert
    m_handle = WinDivertOpen(
        m_filter.c_str(),
        WINDIVERT_LAYER_NETWORK,
        m_priority,
        0
    );

    if (m_handle == INVALID_HANDLE_VALUE) {
        DWORD error = GetLastError();
        std::cerr << "[WinDivert] Failed to open: " << error << std::endl;
        set_last_error(get_windivert_error(error));
        return false;
    }

    // Устанавливаем параметры
    if (!WinDivertSetParam(m_handle, WINDIVERT_PARAM_QUEUE_LEN, 8192)) {
        std::cerr << "[WinDivert] Failed to set queue length" << std::endl;
    }

    if (!WinDivertSetParam(m_handle, WINDIVERT_PARAM_QUEUE_TIME, m_timeout_ms)) {
        std::cerr << "[WinDivert] Failed to set queue time" << std::endl;
    }

    m_running = true;
    
    try {
        m_thread = std::make_unique<std::thread>(&WinDivertWrapper::worker_thread, this);
    } catch (const std::exception& e) {
        std::cerr << "[WinDivert] Failed to create thread: " << e.what() << std::endl;
        m_running = false;
        WinDivertClose(m_handle);
        m_handle = INVALID_HANDLE_VALUE;
        return false;
    }

    std::cout << "[WinDivert] Started successfully" << std::endl;
    return true;
}

void WinDivertWrapper::stop() {
    if (!m_running) {
        return;
    }

    std::cout << "[WinDivert] Stopping..." << std::endl;
    
    m_running = false;
    
    if (m_thread && m_thread->joinable()) {
        m_thread->join();
        m_thread.reset();
    }

    if (m_handle != INVALID_HANDLE_VALUE) {
        WinDivertClose(m_handle);
        m_handle = INVALID_HANDLE_VALUE;
    }

    // Очищаем очередь
    {
        std::lock_guard<std::mutex> lock(m_queue_mutex);
        while (!m_packet_queue.empty()) {
            m_packet_queue.pop();
        }
    }

    std::cout << "[WinDivert] Stopped" << std::endl;
}

bool WinDivertWrapper::set_filter(const std::string& filter) {
    if (!is_filter_valid(filter)) {
        std::cerr << "[WinDivert] Invalid filter: " << filter << std::endl;
        return false;
    }

    if (m_running) {
        // Нужно перезапустить с новым фильтром
        stop();
        m_filter = filter;
        return start();
    } else {
        m_filter = filter;
        return true;
    }
}

void WinDivertWrapper::worker_thread() {
    std::cout << "[WinDivert] Worker thread started" << std::endl;

    uint8_t packet[0xFFFF];
    WINDIVERT_ADDRESS addr;
    UINT packet_len;

    while (m_running) {
        // Получаем пакет
        if (!WinDivertRecv(m_handle, packet, sizeof(packet), &addr, &packet_len)) {
            DWORD error = GetLastError();
            if (error != ERROR_NO_DATA && error != WINDIVERT_ERROR_NO_FILTER) {
                std::cerr << "[WinDivert] Recv error: " << error << std::endl;
                m_stats.receive_errors++;
            }
            continue;
        }

        // Обновляем статистику
        m_stats.packets_received++;
        m_stats.bytes_received += packet_len;

        // Обрабатываем пакет через callback
        if (m_callback) {
            // Создаем копию пакета для очереди
            std::vector<uint8_t> packet_copy(packet, packet + packet_len);
            
            {
                std::lock_guard<std::mutex> lock(m_queue_mutex);
                
                if (m_packet_queue.size() < m_max_queue_size) {
                    m_packet_queue.push({std::move(packet_copy), addr});
                    m_stats.queue_size = m_packet_queue.size();
                } else {
                    m_stats.packets_dropped++;
                }
            }
            
            m_queue_cv.notify_one();
        } else {
            // Если нет callback'а, просто отправляем обратно
            if (!WinDivertSend(m_handle, packet, packet_len, &addr, NULL)) {
                m_stats.send_errors++;
            } else {
                m_stats.packets_sent++;
                m_stats.bytes_sent += packet_len;
            }
        }
    }

    std::cout << "[WinDivert] Worker thread stopped" << std::endl;
}

bool WinDivertWrapper::process_packet(uint8_t* packet, size_t packet_len,
                                      const WINDIVERT_ADDRESS* addr) {
    if (!m_callback) {
        return false;
    }

    bool send_original = m_callback(packet, packet_len, addr);

    if (send_original) {
        if (!WinDivertSend(m_handle, packet, static_cast<UINT>(packet_len), addr, NULL)) {
            m_stats.send_errors++;
            return false;
        }
        m_stats.packets_sent++;
        m_stats.bytes_sent += packet_len;
    }

    return true;
}

bool WinDivertWrapper::send_packet(const uint8_t* packet, size_t packet_len,
                                   const WINDIVERT_ADDRESS* addr) {
    if (!m_running || m_handle == INVALID_HANDLE_VALUE) {
        return false;
    }

    if (!WinDivertSend(m_handle, packet, static_cast<UINT>(packet_len), addr, NULL)) {
        m_stats.send_errors++;
        return false;
    }

    m_stats.packets_sent++;
    m_stats.bytes_sent += packet_len;
    
    return true;
}

bool WinDivertWrapper::send_packets(const std::vector<std::pair<std::vector<uint8_t>,
                                    WINDIVERT_ADDRESS>>& packets) {
    bool success = true;
    for (const auto& p : packets) {
        if (!send_packet(p.first.data(), p.first.size(), &p.second)) {
            success = false;
        }
    }
    return success;
}

bool WinDivertWrapper::wait_for_packets(int timeout_ms) {
    std::unique_lock<std::mutex> lock(m_queue_mutex);
    
    if (m_packet_queue.empty()) {
        m_queue_cv.wait_for(lock, std::chrono::milliseconds(timeout_ms));
    }
    
    size_t processed = 0;
    while (!m_packet_queue.empty() && processed < 100) {
        auto item = std::move(m_packet_queue.front());
        m_packet_queue.pop();
        lock.unlock();
        
        process_packet(item.data.data(), item.data.size(), &item.addr);
        processed++;
        
        lock.lock();
    }
    
    m_stats.queue_size = m_packet_queue.size();
    
    return !m_packet_queue.empty();
}

void WinDivertWrapper::set_last_error(const std::string& error) {
    m_last_error = error;
    std::cerr << "[WinDivert] Error: " << error << std::endl;
}

std::string WinDivertWrapper::get_windivert_error(DWORD error_code) {
    switch (error_code) {
        case ERROR_ACCESS_DENIED:
            return "Access denied - run as administrator";
        case ERROR_FILE_NOT_FOUND:
            return "WinDivert driver not installed";
        case ERROR_INVALID_PARAMETER:
            return "Invalid filter parameter";
        case ERROR_NOT_ENOUGH_MEMORY:
            return "Not enough memory";
        case WINDIVERT_ERROR_NO_FILTER:
            return "No filter specified";
        case WINDIVERT_ERROR_INVALID_FILTER:
            return "Invalid filter syntax";
        default:
            return "Unknown error: " + std::to_string(error_code);
    }
}

bool WinDivertWrapper::is_filter_valid(const std::string& filter) {
    HANDLE handle = WinDivertOpen(filter.c_str(), WINDIVERT_LAYER_NETWORK, 0, 0);
    if (handle == INVALID_HANDLE_VALUE) {
        DWORD error = GetLastError();
        std::cerr << "[WinDivert] Filter validation failed: " 
                  << get_windivert_error(error) << std::endl;
        return false;
    }
    WinDivertClose(handle);
    return true;
}

namespace WinDivertUtils {
    std::string create_http_filter(bool outbound) {
        return (outbound ? "outbound and " : "inbound and ") +
               std::string("tcp.DstPort == 80 or tcp.SrcPort == 80");
    }

    std::string create_https_filter(bool outbound) {
        return (outbound ? "outbound and " : "inbound and ") +
               std::string("tcp.DstPort == 443 or tcp.SrcPort == 443");
    }

    std::string create_all_filter() {
        return "true";
    }

    std::string addr_to_string(const WINDIVERT_ADDRESS* addr) {
        std::stringstream ss;
        ss << "IfIdx=" << addr->IfIdx << ", SubIfIdx=" << addr->SubIfIdx
           << ", Direction=" << (addr->Direction == WINDIVERT_DIRECTION_OUTBOUND ? "OUT" : "IN");
        return ss.str();
    }

    bool is_windivert_available() {
        HANDLE handle = WinDivertOpen("false", WINDIVERT_LAYER_NETWORK, 0, 0);
        if (handle == INVALID_HANDLE_VALUE) {
            return false;
        }
        WinDivertClose(handle);
        return true;
    }

    std::string get_windivert_version() {
        // В реальном коде можно получить версию драйвера
        return "2.2.0";
    }

    void log_packet(const uint8_t* packet, size_t len,
                   const WINDIVERT_ADDRESS* addr, const std::string& prefix) {
        std::cout << prefix << " Packet: len=" << len
                  << ", " << addr_to_string(addr) << std::endl;
        
        // Логируем первые 64 байта для отладки
        std::cout << prefix << " Data: ";
        for (size_t i = 0; i < std::min(len, size_t(64)); i++) {
            std::cout << std::hex << std::setw(2) << std::setfill('0')
                      << static_cast<int>(packet[i]) << " ";
            if ((i + 1) % 16 == 0) std::cout << std::endl << prefix << "       ";
        }
        std::cout << std::dec << std::endl;
    }
}