#include "../include/win_divert_wrapper.hpp"
#include "../include/strategies.hpp"
#include "../include/ipc.hpp"
#include <iostream>
#include <memory>
#include <csignal>
#include <atomic>
#include <thread>
#include <vector>
#include <map>

// Глобальные переменные для доступа из signal handler
std::unique_ptr<WinDivertWrapper> g_windivert;
std::unique_ptr<StrategyManager> g_strategy_manager;
std::unique_ptr<IPC> g_ipc;
std::atomic<bool> g_running{true};
std::atomic<bool> g_engine_ready{false};

// Статистика
struct GlobalStats {
    uint64_t total_packets{0};
    uint64_t total_bytes{0};
    uint64_t start_time{0};
    uint64_t packets_per_second{0};
    uint64_t bytes_per_second{0};
    std::map<StrategyType, uint64_t> strategy_usage;
};

GlobalStats g_stats;

// Обработчик сигналов
void signal_handler(int signal) {
    std::cout << "\n[MAIN] Signal " << signal << " received, shutting down..." << std::endl;
    g_running = false;
    
    if (signal == SIGINT || signal == SIGTERM) {
        // Принудительный выход через 3 секунды если не завершилось
        std::thread([]() {
            std::this_thread::sleep_for(std::chrono::seconds(3));
            if (g_running) {
                std::cerr << "[MAIN] Forced exit" << std::endl;
                exit(1);
            }
        }).detach();
    }
}

// Callback для обработки пакетов из WinDivert
bool packet_callback(uint8_t* packet, size_t packet_len, const WINDIVERT_ADDRESS* addr) {
    if (!g_running || !g_strategy_manager || !g_engine_ready) {
        return true; // Пропускаем пакет дальше
    }

    try {
        // Создаем объект пакета
        auto pkt = std::make_shared<Packet>(packet, packet_len);
        
        // Обновляем статистику
        g_stats.total_packets++;
        g_stats.total_bytes += packet_len;
        
        // Обрабатываем пакет текущей стратегией
        auto result = g_strategy_manager->process_packet(pkt);
        
        if (result.modified && g_strategy_manager->get_active_strategy()) {
            g_stats.strategy_usage[g_strategy_manager->get_active_strategy()->type()]++;
        }
        
        // Отправляем обработанные пакеты
        for (const auto& processed_pkt : result.packets) {
            if (processed_pkt->raw_data() != packet) {
                // Это новый/модифицированный пакет
                g_windivert->send_packet(processed_pkt->raw_data(),
                                         processed_pkt->raw_length(),
                                         addr);
            }
        }
        
        // Возвращаем false если не нужно отправлять оригинал
        return !result.modified;
        
    } catch (const std::exception& e) {
        std::cerr << "[MAIN] Error processing packet: " << e.what() << std::endl;
        return true; // Пропускаем оригинал
    } catch (...) {
        std::cerr << "[MAIN] Unknown error processing packet" << std::endl;
        return true;
    }
}

// Функция для периодической отправки статистики
void stats_thread_func() {
    std::cout << "[MAIN] Stats thread started" << std::endl;
    
    auto last_stats_time = std::chrono::steady_clock::now();
    uint64_t last_packets = 0;
    uint64_t last_bytes = 0;
    
    while (g_running) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        
        if (!g_ipc || !g_engine_ready) {
            continue;
        }
        
        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            now - last_stats_time).count();
        
        if (elapsed >= 1000) {
            IPCStats stats = {};
            
            // Основная статистика
            stats.total_packets = g_stats.total_packets;
            stats.bytes_processed = g_stats.total_bytes;
            
            // Статистика от WinDivert
            if (g_windivert) {
                auto wd_stats = g_windivert->get_stats();
                stats.modified_packets = wd_stats.packets_modified;
                stats.dropped_packets = wd_stats.packets_dropped;
            }
            
            // Статистика от стратегии
            if (g_strategy_manager) {
                auto strategy_stats = g_strategy_manager->get_all_stats();
                for (const auto& [type, s_stats] : strategy_stats) {
                    stats.modified_packets += s_stats.modified_packets;
                    stats.dropped_packets += s_stats.dropped_packets;
                }
                stats.active_strategy = static_cast<uint8_t>(
                    g_strategy_manager->get_active_strategy() ? 
                    g_strategy_manager->get_active_strategy()->type() : 0
                );
            }
            
            // Вычисляем скорость
            uint64_t packets_delta = stats.total_packets - last_packets;
            uint64_t bytes_delta = stats.bytes_processed - last_bytes;
            
            stats.packets_per_second = packets_delta;
            stats.bytes_per_second = bytes_delta;
            
            // Uptime
            stats.uptime_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                now - g_stats.start_time).count();
            
            // Активные соединения
            stats.active_connections = g_strategy_manager ? 
                g_strategy_manager->get_active_connections() : 0;
            
            // Отправляем статистику
            g_ipc->send_stats(stats);
            
            last_packets = stats.total_packets;
            last_bytes = stats.bytes_processed;
            last_stats_time = now;
        }
    }
    
    std::cout << "[MAIN] Stats thread stopped" << std::endl;
}

// Функция для логирования
void log_thread_func() {
    std::cout << "[MAIN] Log thread started" << std::endl;
    
    std::vector<std::string> log_buffer;
    const size_t MAX_LOG_BUFFER = 100;
    
    while (g_running) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        
        // Здесь можно добавить обработку логов
    }
    
    std::cout << "[MAIN] Log thread stopped" << std::endl;
}

// Парсинг аргументов командной строки
void parse_arguments(int argc, char* argv[]) {
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        
        if (arg == "--help" || arg == "-h") {
            std::cout << "Supreme Bypass Engine v1.0.0" << std::endl;
            std::cout << "Usage: supreme-bypass-engine.exe [options]" << std::endl;
            std::cout << "Options:" << std::endl;
            std::cout << "  --help, -h     Show this help" << std::endl;
            std::cout << "  --version, -v  Show version" << std::endl;
            std::cout << "  --verbose      Enable verbose logging" << std::endl;
            exit(0);
        } else if (arg == "--version" || arg == "-v") {
            std::cout << "Supreme Bypass Engine v1.0.0" << std::endl;
            exit(0);
        } else if (arg == "--verbose") {
            std::cout << "[MAIN] Verbose mode enabled" << std::endl;
            // Включить подробное логирование
        }
    }
}

int main(int argc, char* argv[]) {
    // Парсим аргументы
    parse_arguments(argc, argv);
    
    // Устанавливаем обработчики сигналов
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    // Устанавливаем кодировку консоли
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    
    std::cout << "=========================================" << std::endl;
    std::cout << "   Supreme Bypass Engine v1.0.0" << std::endl;
    std::cout << "   (C) 2026 Supreme Bypass Team" << std::endl;
    std::cout << "=========================================" << std::endl;
    std::cout << "Starting..." << std::endl;

    g_stats.start_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();

    try {
        // Инициализируем IPC
        std::cout << "[MAIN] Initializing IPC..." << std::endl;
        g_ipc = std::make_unique<IPC>();
        if (!g_ipc->initialize()) {
            throw std::runtime_error("Failed to initialize IPC");
        }
        
        // Устанавливаем callback для команд
        g_ipc->on_start([](const std::string& strategy, const std::string& provider) {
            std::cout << "[MAIN] Starting bypass with strategy: " << strategy 
                      << " for provider: " << provider << std::endl;
            
            g_ipc->send_log("Starting bypass...", 1);
            
            try {
                // Создаем менеджер стратегий
                g_strategy_manager = std::make_unique<StrategyManager>();
                
                // Выбираем стратегию
                StrategyType type = StrategyType::ALT1_SPLIT;
                if (strategy.find("ALT2") != std::string::npos) {
                    type = StrategyType::ALT2_TTL;
                } else if (strategy.find("ALT3") != std::string::npos) {
                    type = StrategyType::ALT3_FAKE;
                } else if (strategy.find("ALT4") != std::string::npos) {
                    type = StrategyType::ALT4_AGGRESSIVE;
                } else if (strategy.find("ALT5") != std::string::npos) {
                    type = StrategyType::ALT5_TLS;
                }
                
                if (!g_strategy_manager->set_active_strategy(type)) {
                    throw std::runtime_error("Failed to set strategy");
                }
                
                g_ipc->send_log("Strategy activated: " + strategy, 1);
                
                // Запускаем WinDivert
                g_windivert = std::make_unique<WinDivertWrapper>(
                    "outbound and tcp.DstPort == 80 or tcp.DstPort == 443"
                );
                g_windivert->set_packet_callback(packet_callback);
                
                if (g_windivert->start()) {
                    g_engine_ready = true;
                    g_ipc->send_log("Bypass started successfully", 1);
                } else {
                    throw std::runtime_error("Failed to start WinDivert");
                }
                
            } catch (const std::exception& e) {
                std::cerr << "[MAIN] Error starting bypass: " << e.what() << std::endl;
                g_ipc->send_error(100, e.what());
                g_engine_ready = false;
            }
        });
        
        g_ipc->on_stop([]() {
            std::cout << "[MAIN] Stopping bypass..." << std::endl;
            g_ipc->send_log("Stopping bypass...", 1);
            
            g_engine_ready = false;
            g_windivert.reset();
            g_strategy_manager.reset();
            
            g_ipc->send_log("Bypass stopped", 1);
        });
        
        g_ipc->on_parameter_change([](const std::string& name, const std::string& value) {
            std::cout << "[MAIN] Parameter change: " << name << " = " << value << std::endl;
            
            if (g_strategy_manager && g_strategy_manager->get_active_strategy()) {
                g_strategy_manager->get_active_strategy()->set_parameter(name, value);
                g_ipc->send_log("Parameter updated: " + name, 1);
            }
        });
        
        g_ipc->on_stats_request([]() -> IPCStats {
            IPCStats stats = {};
            if (g_engine_ready) {
                // Заполняем статистику
            }
            return stats;
        });
        
        // Запускаем IPC
        std::cout << "[MAIN] Starting IPC..." << std::endl;
        if (!g_ipc->start()) {
            throw std::runtime_error("Failed to start IPC");
        }
        
        g_ipc->send_log("Engine ready", 1);
        g_ipc->send_log("Waiting for commands...", 1);

        // Запускаем потоки
        std::cout << "[MAIN] Starting stats thread..." << std::endl;
        std::thread stats_thread(stats_thread_func);
        
        std::cout << "[MAIN] Starting log thread..." << std::endl;
        std::thread log_thread(log_thread_func);

        std::cout << "[MAIN] Engine is running. Press Ctrl+C to exit." << std::endl;
        std::cout << "[MAIN] Waiting for commands from UI..." << std::endl;
        
        // Главный цикл
        while (g_running) {
            // Обрабатываем пакеты из очереди WinDivert
            if (g_windivert && g_engine_ready) {
                g_windivert->wait_for_packets(100);
            } else {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }

        // Корректное завершение
        std::cout << "[MAIN] Shutting down threads..." << std::endl;
        
        g_engine_ready = false;
        
        if (stats_thread.joinable()) {
            stats_thread.join();
        }
        
        if (log_thread.joinable()) {
            log_thread.join();
        }
        
        g_windivert.reset();
        g_strategy_manager.reset();
        
        if (g_ipc) {
            g_ipc->send_log("Engine shutting down", 1);
            g_ipc->stop();
            g_ipc.reset();
        }

    } catch (const std::exception& e) {
        std::cerr << "[MAIN] Fatal error: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "[MAIN] Unknown fatal error" << std::endl;
        return 1;
    }

    std::cout << "[MAIN] Shutdown complete" << std::endl;
    std::cout << "=========================================" << std::endl;
    return 0;
}