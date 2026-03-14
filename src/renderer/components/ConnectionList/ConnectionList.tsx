import React from 'react';
import { useSelector } from 'react-redux';
import { RootState } from '../../store';
import { FaArrowUp, FaArrowDown, FaGlobe, FaServer } from 'react-icons/fa';
import './ConnectionList.scss';

interface ConnectionListProps {
    limit?: number;
    showAll?: boolean;
}

const ConnectionList: React.FC<ConnectionListProps> = ({ limit = 10, showAll = false }) => {
    const connections = useSelector((state: RootState) => state.connections);
    const displayConnections = showAll ? connections : connections.slice(0, limit);

    const formatBytes = (bytes: number): string => {
        if (bytes === 0) return '0 B';
        const k = 1024;
        const sizes = ['B', 'KB', 'MB'];
        const i = Math.floor(Math.log(bytes) / Math.log(k));
        return `${(bytes / Math.pow(k, i)).toFixed(1)} ${sizes[i]}`;
    };

    const getProtocolIcon = (protocol: string) => {
        switch (protocol) {
            case 'TCP':
                return <FaGlobe className="connection-item__protocol-icon" />;
            case 'UDP':
                return <FaServer className="connection-item__protocol-icon" />;
            default:
                return <FaGlobe />;
        }
    };

    if (displayConnections.length === 0) {
        return (
            <div className="connection-list connection-list--empty">
                <div className="connection-list__empty-icon">🔌</div>
                <div className="connection-list__empty-text">Нет активных соединений</div>
            </div>
        );
    }

    return (
        <div className="connection-list">
            <div className="connection-list__header">
                <div className="connection-list__cell">Протокол</div>
                <div className="connection-list__cell">Локальный адрес</div>
                <div className="connection-list__cell">Удаленный адрес</div>
                <div className="connection-list__cell">Статус</div>
                <div className="connection-list__cell">Отправлено</div>
                <div className="connection-list__cell">Получено</div>
            </div>

            {displayConnections.map(conn => (
                <div key={conn.id} className="connection-item">
                    <div className="connection-item__cell">
                        {getProtocolIcon(conn.protocol)}
                        <span>{conn.protocol}</span>
                    </div>

                    <div className="connection-item__cell">
                        <span className="connection-item__address">
                            {conn.srcIp}:{conn.srcPort}
                        </span>
                    </div>

                    <div className="connection-item__cell">
                        <span className="connection-item__address">
                            {conn.dstIp}:{conn.dstPort}
                        </span>
                    </div>

                    <div className="connection-item__cell">
                        <span className={`connection-item__state connection-item__state--${conn.state.toLowerCase()}`}>
                            {conn.state}
                        </span>
                    </div>

                    <div className="connection-item__cell">
                        <div className="connection-item__traffic">
                            <FaArrowUp className="connection-item__traffic-icon--up" />
                            <span>{formatBytes(conn.bytesSent)}</span>
                        </div>
                    </div>

                    <div className="connection-item__cell">
                        <div className="connection-item__traffic">
                            <FaArrowDown className="connection-item__traffic-icon--down" />
                            <span>{formatBytes(conn.bytesReceived)}</span>
                        </div>
                    </div>
                </div>
            ))}

            {!showAll && connections.length > limit && (
                <div className="connection-list__more">
                    <a href="#/connections">Показать все ({connections.length - limit} еще)</a>
                </div>
            )}
        </div>
    );
};

export default ConnectionList;