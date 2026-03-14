import React, { useEffect, useState } from 'react';
import { useSelector } from 'react-redux';
import { RootState } from '../store';
import { useIPC } from '../contexts/IPCContext';
import StatsCard from '../components/StatsCard/StatsCard';
import TrafficChart from '../components/TrafficChart/TrafficChart';
import ConnectionList from '../components/ConnectionList/ConnectionList';
import StrategySelector from '../components/StrategySelector/StrategySelector';
import {
    FaNetworkWired,
    FaShieldAlt,
    FaExchangeAlt,
    FaClock,
    FaPlay,
    FaStop
} from 'react-icons/fa';
import './Dashboard.scss';

const Dashboard: React.FC = () => {
    const { startEngine, stopEngine, isConnected } = useIPC();
    const stats = useSelector((state: RootState) => state.stats);
    const engineRunning = useSelector((state: RootState) => state.engine);
    const provider = useSelector((state: RootState) => state.provider);
    const [trafficHistory, setTrafficHistory] = useState<Array<{ time: string; in: number; out: number }>>([]);

    useEffect(() => {
        // Собираем историю трафика для графика
        const interval = setInterval(() => {
            if (stats) {
                setTrafficHistory(prev => {
                    const newPoint = {
                        time: new Date().toLocaleTimeString(),
                        in: stats.bytesReceived || 0,
                        out: stats.bytesSent || 0
                    };
                    const newHistory = [...prev, newPoint];
                    if (newHistory.length > 30) newHistory.shift();
                    return newHistory;
                });
            }
        }, 2000);

        return () => clearInterval(interval);
    }, [stats]);

    const handleStart = async () => {
        if (provider?.name) {
            await startEngine('ALT4_AGGRESSIVE', provider.name);
        }
    };

    const handleStop = async () => {
        await stopEngine();
    };

    const formatNumber = (num: number = 0): string => {
        return num.toLocaleString();
    };

    const formatBytes = (bytes: number = 0): string => {
        if (bytes === 0) return '0 B';
        const k = 1024;
        const sizes = ['B', 'KB', 'MB', 'GB'];
        const i = Math.floor(Math.log(bytes) / Math.log(k));
        return `${(bytes / Math.pow(k, i)).toFixed(1)} ${sizes[i]}`;
    };

    return (
        <div className="dashboard">
            <div className="dashboard__header">
                <h1 className="dashboard__title">
                    <FaNetworkWired className="dashboard__title-icon" />
                    Дашборд
                </h1>

                <div className="dashboard__actions">
                    {!engineRunning ? (
                        <button 
                            className="dashboard__button dashboard__button--start"
                            onClick={handleStart}
                            disabled={!isConnected}
                        >
                            <FaPlay />
                            <span>Запустить обход</span>
                        </button>
                    ) : (
                        <button 
                            className="dashboard__button dashboard__button--stop"
                            onClick={handleStop}
                        >
                            <FaStop />
                            <span>Остановить</span>
                        </button>
                    )}
                </div>
            </div>

            <div className="dashboard__stats-grid">
                <StatsCard
                    title="Всего пакетов"
                    value={formatNumber(stats?.totalPackets)}
                    icon={FaExchangeAlt}
                    color="#4facfe"
                    change={stats?.packetsPerSecond ? `+${stats.packetsPerSecond}/s` : undefined}
                />

                <StatsCard
                    title="Модифицировано"
                    value={formatNumber(stats?.modifiedPackets)}
                    icon={FaShieldAlt}
                    color="#a78bfa"
                    percent={stats?.totalPackets ? 
                        ((stats.modifiedPackets / stats.totalPackets) * 100).toFixed(1) + '%' : '0%'}
                />

                <StatsCard
                    title="Трафик (входящий)"
                    value={formatBytes(stats?.bytesReceived)}
                    icon={FaNetworkWired}
                    color="#34d399"
                    subValue={`${((stats?.bytesReceived || 0) / 1024 / 1024).toFixed(1)} MB`}
                />

                <StatsCard
                    title="Трафик (исходящий)"
                    value={formatBytes(stats?.bytesSent)}
                    icon={FaNetworkWired}
                    color="#f87171"
                    subValue={`${((stats?.bytesSent || 0) / 1024 / 1024).toFixed(1)} MB`}
                />
            </div>

            <div className="dashboard__charts">
                <div className="dashboard__chart-card">
                    <div className="dashboard__card-header">
                        <h3>Трафик в реальном времени</h3>
                        <div className="dashboard__legend">
                            <span className="dashboard__legend-item dashboard__legend-item--in">
                                Входящий
                            </span>
                            <span className="dashboard__legend-item dashboard__legend-item--out">
                                Исходящий
                            </span>
                        </div>
                    </div>
                    <TrafficChart data={trafficHistory} />
                </div>

                <div className="dashboard__chart-card">
                    <div className="dashboard__card-header">
                        <h3>Активные стратегии</h3>
                        <StrategySelector />
                    </div>
                    {/* Здесь можно добавить график эффективности стратегий */}
                </div>
            </div>

            <div className="dashboard__connections">
                <div className="dashboard__card-header">
                    <h3>Активные соединения</h3>
                    <span className="dashboard__badge">
                        {stats?.activeConnections || 0} активных
                    </span>
                </div>
                <ConnectionList limit={5} />
            </div>
        </div>
    );
};

export default Dashboard;