#include "../include/win_divert_wrapper.hpp"
#include "../include/strategies.hpp"
#include "../include/ipc.hpp"
#include <iostream>
#include <memory>
#include <csignal>
#include <atomic>
#include <thread>

// Глобальные указатели для доступа из signal handler
std::unique_ptr<WinDivertWrapper> g_windivert;
std::unique_ptr<StrategyManager> g_strategy_manager;
std::unique_ptr<IPC> g_ipc;
std::atomic<bool> g_running{true};

// Signal handler для корректного завершения
void signal_handler(int signal) {
    std::cout << "[MAIN] Signal " << signal << " received, shutting down..." << std::endl;
    g_running = false;
}

// Callback для обработки пакетов из WinDivert
bool packet_callback(uint8_t* packet, size_t packet_len, const WINDIVERT_ADDRESS* addr) {
    if (!g_running || !g_strategy_manager) {
        return true;  // Пропускаем пакет дальше
    }

    try {
        // Создаем объект пакета
        auto pkt = std::make_shared<Packet>(packet, packet_len);
        
        // Обрабатываем пакет текущей стратегией
        auto result = g_strategy_manager->process_packet(pkt);
        
        // Отправляем обработанные пакеты
        for (const auto& processed_pkt : result.packets) {
            if (processed_pkt->raw_data() != packet) {
                // Это новый/модифицированный пакет
                g_windivert->send_packet(processed_pkt->raw_data(),
                                         processed_pkt->raw_length(),
                                         addr);
            } else {
                // Оригинальный пакет будет отправлен автоматически
                // (возвращаем true из callback)
            }
        }
        
        // Возвращаем false если не нужно отправлять оригинал
        return !result.modified;
        
    } catch (const std::exception& e) {
        std::cerr << "[MAIN] Error processing packet: " << e.what() << std::endl;
        return true;  // Пропускаем оригинал
    }
}

// Функция для периодической отправки статистики
void stats_thread_func() {
    while (g_running) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        
        if (g_ipc && g_strategy_manager && g_windivert) {
            IPCStats stats = {};
            
            // WinDivert статистика
            auto wd_stats = g_windivert->get_stats();
            stats.total_packets = wd_stats.packets_received;
            stats.bytes_processed = wd_stats.bytes_received;
            
            // Стратегия статистика
            auto strategy_stats = g_strategy_manager->get_all_stats();
            for (const auto& [type, s_stats] : strategy_stats) {
                stats.modified_packets += s_stats.modified_packets;
                stats.dropped_packets += s_stats.dropped_packets;
            }
            
            // Вычисляем скорость
            static uint64_t last_packets = 0;
            static auto last_time = std::chrono::steady_clock::now();
            
            auto now = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
                now - last_time).count();
            
            if (elapsed >= 1) {
                stats.packets_per_second = (stats.total_packets - last_packets) / elapsed;
                last_packets = stats.total_packets;
                last_time = now;
            }
            
            // Uptime
            static auto start_time = std::chrono::steady_clock::now();
            stats.uptime_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                now - start_time).count();
            
            g_ipc->send_stats(stats);
        }
    }
}

int main(int argc, char* argv[]) {
    std::cout << "=========================================" << std::endl;
    std::cout << "   Supreme Bypass Engine v1.0.0" << std::endl;
    std::cout << "=========================================" << std::endl;
    std::cout << "Starting..." << std::endl;

    // Устанавливаем обработчики сигналов
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    try {
        // Инициализируем IPC
        g_ipc = std::make_unique<IPC>();
        g_ipc->initialize();
        
        // Устанавливаем callback для команд
        g_ipc->on_start([](const std::string& strategy, const std::string& provider) {
            std::cout << "[MAIN] Starting bypass with strategy: " << strategy 
                      << " for provider: " << provider << std::endl;
            
            g_ipc->send_log("Starting bypass...", 1);
            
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
            
            g_strategy_manager->set_active_strategy(type);
            
            // Запускаем WinDivert
            g_windivert = std::make_unique<WinDivertWrapper>(
                "outbound and tcp.DstPort == 80 or tcp.DstPort == 443"
            );
            g_windivert->set_packet_callback(packet_callback);
            
            if (g_windivert->start()) {
                g_ipc->send_log("Bypass started successfully", 1);
            } else {
                g_ipc->send_error(100, "Failed to start WinDivert");
            }
        });
        
        g_ipc->on_stop([]() {
            std::cout << "[MAIN] Stopping bypass..." << std::endl;
            g_ipc->send_log("Stopping bypass...", 1);
            
            g_windivert.reset();
            g_strategy_manager.reset();
            
            g_ipc->send_log("Bypass stopped", 1);
        });
        
        g_ipc->on_parameter_change([](const std::string& name, const std::string& value) {
            std::cout << "[MAIN] Parameter change: " << name << " = " << value << std::endl;
            
            if (g_strategy_manager && g_strategy_manager->get_active_strategy()) {
                g_strategy_manager->get_active_strategy()->set_parameter(name, value);
            }
        });
        
        // Запускаем IPC
        g_ipc->start();
        g_ipc->send_log("Engine ready", 1);

        // Запускаем поток статистики
        std::thread stats_thread(stats_thread_func);

        // Главный цикл
        std::cout << "[MAIN] Running. Press Ctrl+C to exit." << std::endl;
        
        while (g_running) {
            // Обрабатываем пакеты из очереди WinDivert
            if (g_windivert) {
                g_windivert->wait_for_packets(100);
            } else {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }

        // Корректное завершение
        stats_thread.join();
        
        g_windivert.reset();
        g_strategy_manager.reset();
        g_ipc->stop();
        g_ipc.reset();

    } catch (const std::exception& e) {
        std::cerr << "[MAIN] Fatal error: " << e.what() << std::endl;
        return 1;
    }

    std::cout << "[MAIN] Shutdown complete" << std::endl;
    return 0;
}