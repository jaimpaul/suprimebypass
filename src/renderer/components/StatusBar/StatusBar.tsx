import React from 'react';
import { useSelector } from 'react-redux';
import { RootState } from '../../store';
import { 
    FaNetworkWired, 
    FaShieldAlt, 
    FaClock, 
    FaArrowUp, 
    FaArrowDown 
} from 'react-icons/fa';
import './StatusBar.scss';

const StatusBar: React.FC = () => {
    const stats = useSelector((state: RootState) => state.stats);
    const provider = useSelector((state: RootState) => state.provider);
    const engineRunning = useSelector((state: RootState) => state.engine);

    const formatBytes = (bytes: number): string => {
        if (bytes === 0) return '0 B';
        const k = 1024;
        const sizes = ['B', 'KB', 'MB', 'GB'];
        const i = Math.floor(Math.log(bytes) / Math.log(k));
        return `${(bytes / Math.pow(k, i)).toFixed(1)} ${sizes[i]}`;
    };

    const formatUptime = (ms: number): string => {
        const seconds = Math.floor(ms / 1000);
        const minutes = Math.floor(seconds / 60);
        const hours = Math.floor(minutes / 60);
        const days = Math.floor(hours / 24);

        if (days > 0) return `${days}д ${hours % 24}ч`;
        if (hours > 0) return `${hours}ч ${minutes % 60}м`;
        if (minutes > 0) return `${minutes}м ${seconds % 60}с`;
        return `${seconds}с`;
    };

    return (
        <div className="status-bar">
            <div className="status-bar__section">
                <div className="status-bar__item">
                    <FaNetworkWired className="status-bar__icon" />
                    <span className="status-bar__label">
                        {provider?.name || 'Неизвестно'}
                    </span>
                    {provider?.asn && (
                        <span className="status-bar__value">({provider.asn})</span>
                    )}
                </div>

                <div className="status-bar__item">
                    <FaShieldAlt className="status-bar__icon" />
                    <span className="status-bar__label">
                        {engineRunning ? 'Защищено' : 'Не защищено'}
                    </span>
                </div>
            </div>

            {stats && (
                <div className="status-bar__section">
                    <div className="status-bar__item">
                        <FaArrowUp className="status-bar__icon status-bar__icon--up" />
                        <span className="status-bar__value">
                            {formatBytes(stats.bytesSent || 0)}
                        </span>
                    </div>

                    <div className="status-bar__item">
                        <FaArrowDown className="status-bar__icon status-bar__icon--down" />
                        <span className="status-bar__value">
                            {formatBytes(stats.bytesReceived || 0)}
                        </span>
                    </div>

                    <div className="status-bar__item">
                        <span className="status-bar__label">PPS:</span>
                        <span className="status-bar__value">
                            {stats.packetsPerSecond || 0}
                        </span>
                    </div>
                </div>
            )}

            <div className="status-bar__section">
                {stats && (
                    <div className="status-bar__item">
                        <FaClock className="status-bar__icon" />
                        <span className="status-bar__value">
                            {formatUptime(stats.uptimeMs || 0)}
                        </span>
                    </div>
                )}
            </div>
        </div>
    );
};

export default StatusBar;