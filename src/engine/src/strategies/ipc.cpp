#include "../../include/ipc.hpp"
#include <iostream>
#include <cstring>

IPC::IPC() 
    : m_initialized(false)
    , m_running(false)
    , m_max_queue_size(1000)
    , m_sequence_counter(0) {
    
    // Получаем хендлы stdin/stdout
    m_stdin_read = GetStdHandle(STD_INPUT_HANDLE);
    m_stdout_write = GetStdHandle(STD_OUTPUT_HANDLE);
    
    // Устанавливаем бинарный режим
    SetConsoleMode(m_stdin_read, 0);
    SetConsoleMode(m_stdout_write, 0);
    
    memset(&m_stats, 0, sizeof(m_stats));
}

IPC::~IPC() {
    shutdown();
}

bool IPC::initialize() {
    if (m_initialized) {
        return true;
    }

    std::cout << "[IPC] Initializing..." << std::endl;
    
    m_initialized = true;
    m_start_time = std::chrono::steady_clock::now();
    
    return true;
}

void IPC::shutdown() {
    if (!m_initialized) {
        return;
    }

    stop();
    m_initialized = false;
    
    std::cout << "[IPC] Shutdown complete" << std::endl;
}

bool IPC::start() {
    if (!m_initialized || m_running) {
        return false;
    }

    std::cout << "[IPC] Starting..." << std::endl;
    
    m_running = true;
    
    // Запускаем потоки
    m_read_thread = std::make_unique<std::thread>(&IPC::read_thread_func, this);
    m_write_thread = std::make_unique<std::thread>(&IPC::write_thread_func, this);
    
    // Отправляем приветственное сообщение
    send_log("IPC initialized", 1);
    
    return true;
}

void IPC::stop() {
    if (!m_running) {
        return;
    }

    std::cout << "[IPC] Stopping..." << std::endl;
    
    m_running = false;
    m_queue_cv.notify_all();
    
    if (m_read_thread && m_read_thread->joinable()) {
        m_read_thread->join();
        m_read_thread.reset();
    }
    
    if (m_write_thread && m_write_thread->joinable()) {
        m_write_thread->join();
        m_write_thread.reset();
    }
    
    std::cout << "[IPC] Stopped" << std::endl;
}

void IPC::read_thread_func() {
    std::cout << "[IPC] Reader thread started" << std::endl;
    
    IPCMessage msg;
    
    while (m_running) {
        if (read_message(msg)) {
            handle_command(msg);
        } else {
            // Небольшая задержка при ошибках чтения
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
    
    std::cout << "[IPC] Reader thread stopped" << std::endl;
}

void IPC::write_thread_func() {
    std::cout << "[IPC] Writer thread started" << std::endl;
    
    while (m_running) {
        std::unique_lock<std::mutex> lock(m_queue_mutex);
        
        if (m_message_queue.empty()) {
            m_queue_cv.wait_for(lock, std::chrono::milliseconds(100));
        }
        
        while (!m_message_queue.empty()) {
            auto msg = m_message_queue.front();
            m_message_queue.pop();
            lock.unlock();
            
            if (!write_message(msg)) {
                std::cerr << "[IPC] Failed to write message type: " 
                         << (int)msg.type << std::endl;
            }
            
            lock.lock();
        }
    }
    
    std::cout << "[IPC] Writer thread stopped" << std::endl;
}

bool IPC::read_message(IPCMessage& msg) {
    DWORD bytes_read;
    if (!ReadFile(m_stdin_read, &msg, sizeof(IPCMessage), &bytes_read, NULL)) {
        return false;
    }
    
    return bytes_read == sizeof(IPCMessage);
}

bool IPC::write_message(const IPCMessage& msg) {
    DWORD bytes_written;
    if (!WriteFile(m_stdout_write, &msg, sizeof(IPCMessage), &bytes_written, NULL)) {
        return false;
    }
    
    return bytes_written == sizeof(IPCMessage);
}

void IPC::handle_command(const IPCMessage& cmd) {
    // Обновляем временную метку
    update_timestamp(const_cast<IPCMessage&>(cmd));
    
    switch (cmd.type) {
        case MessageType::CMD_START:
            handle_start(cmd);
            break;
            
        case MessageType::CMD_STOP:
            handle_stop();
            break;
            
        case MessageType::CMD_SET_STRATEGY:
            handle_set_strategy(cmd);
            break;
            
        case MessageType::CMD_GET_STATS:
            handle_get_stats();
            break;
            
        case MessageType::CMD_SET_PARAM:
            handle_set_param(cmd);
            break;
            
        case MessageType::CMD_PING:
            handle_ping();
            break;
            
        case MessageType::CMD_SHUTDOWN:
            m_running = false;
            break;
            
        default:
            std::cerr << "[IPC] Unknown command type: " << (int)cmd.type << std::endl;
            break;
    }
    
    if (m_message_callback) {
        m_message_callback(cmd);
    }
}

void IPC::handle_start(const IPCMessage& msg) {
    std::cout << "[IPC] START command received" << std::endl;
    
    std::string strategy(msg.data.start.strategy);
    std::string provider(msg.data.start.provider);
    
    if (m_start_callback) {
        m_start_callback(strategy, provider);
    }
    
    send_start_event(strategy, provider);
}

void IPC::handle_stop() {
    std::cout << "[IPC] STOP command received" << std::endl;
    
    if (m_stop_callback) {
        m_stop_callback();
    }
    
    send_stop_event();
}

void IPC::handle_set_strategy(const IPCMessage& msg) {
    std::string strategy(msg.data.strategy.strategy_name);
    std::cout << "[IPC] SET_STRATEGY: " << strategy << std::endl;
    
    if (m_param_callback) {
        m_param_callback("strategy", strategy);
    }
}

void IPC::handle_get_stats() {
    if (m_stats_callback) {
        auto stats = m_stats_callback();
        send_stats(stats);
    } else {
        send_stats(m_stats);
    }
}

void IPC::handle_set_param(const IPCMessage& msg) {
    std::string name(msg.data.parameter.name);
    std::string value(msg.data.parameter.value);
    
    std::cout << "[IPC] SET_PARAM: " << name << " = " << value << std::endl;
    
    if (m_param_callback) {
        m_param_callback(name, value);
    }
}

void IPC::handle_ping() {
    IPCMessage pong;
    pong.type = MessageType::RESPONSE_PONG;
    pong.sequence = get_sequence();
    pong.timestamp = GetTickCount();
    pong.data_size = 0;
    
    send_message(pong);
}

bool IPC::send_message(const IPCMessage& msg) {
    std::lock_guard<std::mutex> lock(m_queue_mutex);
    
    if (m_message_queue.size() < m_max_queue_size) {
        m_message_queue.push(msg);
        m_queue_cv.notify_one();
        return true;
    }
    
    return false;
}

bool IPC::send_start_event(const std::string& strategy, const std::string& provider) {
    IPCMessage msg;
    msg.type = MessageType::EVENT_STARTED;
    msg.sequence = get_sequence();
    msg.timestamp = GetTickCount();
    
    strncpy(msg.data.start.strategy, strategy.c_str(), MAX_STRING_SIZE - 1);
    strncpy(msg.data.start.provider, provider.c_str(), MAX_STRING_SIZE - 1);
    
    return send_message(msg);
}

bool IPC::send_stop_event() {
    IPCMessage msg;
    msg.type = MessageType::EVENT_STOPPED;
    msg.sequence = get_sequence();
    msg.timestamp = GetTickCount();
    
    return send_message(msg);
}

bool IPC::send_stats(const IPCStats& stats) {
    IPCMessage msg;
    msg.type = MessageType::EVENT_STATS;
    msg.sequence = get_sequence();
    msg.timestamp = GetTickCount();
    msg.data.stats = stats;
    
    return send_message(msg);
}

bool IPC::send_log(const std::string& text, int level) {
    IPCMessage msg;
    msg.type = MessageType::EVENT_LOG;
    msg.sequence = get_sequence();
    msg.timestamp = GetTickCount();
    msg.data.log.level = level;
    
    strncpy(msg.data.log.text, text.c_str(), MAX_STRING_SIZE - 1);
    
    return send_message(msg);
}

bool IPC::send_error(int code, const std::string& message) {
    IPCMessage msg;
    msg.type = MessageType::EVENT_ERROR;
    msg.sequence = get_sequence();
    msg.timestamp = GetTickCount();
    msg.data.error.code = code;
    
    strncpy(msg.data.error.message, message.c_str(), MAX_STRING_SIZE - 1);
    
    return send_message(msg);
}

uint32_t IPC::get_sequence() {
    return m_sequence_counter++;
}

void IPC::update_timestamp(IPCMessage& msg) {
    msg.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - m_start_time).count();
}

bool IPC::is_message_valid(const IPCMessage& msg) const {
    // Базовая валидация
    if (msg.data_size > MAX_MESSAGE_SIZE) {
        return false;
    }
    return true;
}

size_t IPC::queue_size() const {
    std::lock_guard<std::mutex> lock(m_queue_mutex);
    return m_message_queue.size();
}

IPCStats IPC::get_stats() const {
    std::lock_guard<std::mutex> lock(m_stats_mutex);
    return m_stats;
}

void IPC::update_stats(const IPCStats& stats) {
    std::lock_guard<std::mutex> lock(m_stats_mutex);
    m_stats = stats;
}