import React, { createContext, useContext, useEffect, useState } from 'react';
import { useDispatch } from 'react-redux';
import { logsActions, statsActions, connectionsActions, packetsActions } from '../store';
import { EngineStats, ConnectionInfo, PacketInfo, LogMessage, StrategyType } from '../../shared/types';

interface IPCContextType {
    startEngine: (strategy: string, provider: string) => Promise<boolean>;
    stopEngine: () => Promise<boolean>;
    setStrategy: (strategy: StrategyType) => Promise<boolean>;
    setParameter: (name: string, value: string) => Promise<boolean>;
    getStats: () => Promise<EngineStats | null>;
    ping: () => Promise<boolean>;
    isConnected: boolean;
}

const IPCContext = createContext<IPCContextType | undefined>(undefined);

export const useIPC = () => {
    const context = useContext(IPCContext);
    if (!context) {
        throw new Error('useIPC must be used within IPCProvider');
    }
    return context;
};

interface IPCProviderProps {
    children: React.ReactNode;
}

export const IPCProvider: React.FC<IPCProviderProps> = ({ children }) => {
    const dispatch = useDispatch();
    const [isConnected, setIsConnected] = useState(false);
    const [statsInterval, setStatsInterval] = useState<NodeJS.Timeout | null>(null);

    useEffect(() => {
        // Проверяем соединение
        const checkConnection = async () => {
            const connected = await ping();
            setIsConnected(connected);
        };

        checkConnection();

        // Настраиваем обработчики событий от движка
        const setupEventHandlers = () => {
            if (!window.electronAPI) return;

            // Здесь можно добавить обработку событий от движка
            // через кастомные слушатели
        };

        setupEventHandlers();

        return () => {
            if (statsInterval) clearInterval(statsInterval);
        };
    }, []);

    const startEngine = async (strategy: string, provider: string): Promise<boolean> => {
        try {
            if (!window.electronAPI) return false;
            
            const result = await window.electronAPI.startBypass(strategy, provider);
            
            if (result?.status === 'started') {
                // Запускаем периодический опрос статистики
                const interval = setInterval(async () => {
                    const stats = await getStats();
                    if (stats) {
                        dispatch(statsActions.update(stats));
                    }
                }, 1000);
                setStatsInterval(interval);
                
                return true;
            }
            return false;
        } catch (error) {
            console.error('[IPC] Start engine error:', error);
            return false;
        }
    };

    const stopEngine = async (): Promise<boolean> => {
        try {
            if (!window.electronAPI) return false;
            
            if (statsInterval) {
                clearInterval(statsInterval);
                setStatsInterval(null);
            }
            
            const result = await window.electronAPI.stopBypass();
            return result?.status === 'stopped';
        } catch (error) {
            console.error('[IPC] Stop engine error:', error);
            return false;
        }
    };

    const setStrategy = async (strategy: StrategyType): Promise<boolean> => {
        try {
            if (!window.electronAPI) return false;
            
            // Отправляем команду смены стратегии
            // TODO: реализовать
            return true;
        } catch (error) {
            console.error('[IPC] Set strategy error:', error);
            return false;
        }
    };

    const setParameter = async (name: string, value: string): Promise<boolean> => {
        try {
            if (!window.electronAPI) return false;
            
            // Отправляем параметр
            // TODO: реализовать
            return true;
        } catch (error) {
            console.error('[IPC] Set parameter error:', error);
            return false;
        }
    };

    const getStats = async (): Promise<EngineStats | null> => {
        try {
            if (!window.electronAPI) return null;
            
            const stats = await window.electronAPI.getStats();
            return stats;
        } catch (error) {
            console.error('[IPC] Get stats error:', error);
            return null;
        }
    };

    const ping = async (): Promise<boolean> => {
        try {
            if (!window.electronAPI) return false;
            
            const result = await window.electronAPI.ping();
            return result === true;
        } catch (error) {
            console.error('[IPC] Ping error:', error);
            return false;
        }
    };

    const value = {
        startEngine,
        stopEngine,
        setStrategy,
        setParameter,
        getStats,
        ping,
        isConnected
    };

    return (
        <IPCContext.Provider value={value}>
            {children}
        </IPCContext.Provider>
    );
};