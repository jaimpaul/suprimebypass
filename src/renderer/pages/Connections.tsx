import React, { useState } from 'react';
import { useSelector } from 'react-redux';
import { RootState } from '../store';
import ConnectionList from '../components/ConnectionList/ConnectionList';
import { FaSearch, FaFilter, FaSync, FaDownload } from 'react-icons/fa';
import './Connections.scss';

const Connections: React.FC = () => {
    const [searchTerm, setSearchTerm] = useState('');
    const [filterProtocol, setFilterProtocol] = useState<string>('all');
    const connections = useSelector((state: RootState) => state.connections);

    const filteredConnections = connections.filter(conn => {
        const matchesSearch = searchTerm === '' || 
            conn.srcIp.includes(searchTerm) ||
            conn.dstIp.includes(searchTerm) ||
            `${conn.srcPort}`.includes(searchTerm) ||
            `${conn.dstPort}`.includes(searchTerm);
        
        const matchesProtocol = filterProtocol === 'all' || conn.protocol === filterProtocol;
        
        return matchesSearch && matchesProtocol;
    });

    const totalBytes = connections.reduce((acc, conn) => acc + conn.bytesSent + conn.bytesReceived, 0);
    const totalConnections = connections.length;

    const formatBytes = (bytes: number): string => {
        if (bytes === 0) return '0 B';
        const k = 1024;
        const sizes = ['B', 'KB', 'MB', 'GB'];
        const i = Math.floor(Math.log(bytes) / Math.log(k));
        return `${(bytes / Math.pow(k, i)).toFixed(2)} ${sizes[i]}`;
    };

    return (
        <div className="connections-page">
            <div className="connections-page__header">
                <h1 className="connections-page__title">
                    <FaSync className="connections-page__title-icon" />
                    Активные соединения
                </h1>

                <div className="connections-page__stats">
                    <div className="connections-page__stat">
                        <span className="connections-page__stat-label">Всего:</span>
                        <span className="connections-page__stat-value">{totalConnections}</span>
                    </div>
                    <div className="connections-page__stat">
                        <span className="connections-page__stat-label">Трафик:</span>
                        <span className="connections-page__stat-value">{formatBytes(totalBytes)}</span>
                    </div>
                </div>
            </div>

            <div className="connections-page__filters">
                <div className="connections-page__search">
                    <FaSearch className="connections-page__search-icon" />
                    <input
                        type="text"
                        placeholder="Поиск по IP или порту..."
                        value={searchTerm}
                        onChange={(e) => setSearchTerm(e.target.value)}
                        className="connections-page__search-input"
                    />
                </div>

                <div className="connections-page__filter">
                    <FaFilter className="connections-page__filter-icon" />
                    <select
                        value={filterProtocol}
                        onChange={(e) => setFilterProtocol(e.target.value)}
                        className="connections-page__filter-select"
                    >
                        <option value="all">Все протоколы</option>
                        <option value="TCP">TCP</option>
                        <option value="UDP">UDP</option>
                    </select>
                </div>

                <button className="connections-page__export">
                    <FaDownload />
                    <span>Экспорт</span>
                </button>
            </div>

            <div className="connections-page__content">
                <ConnectionList connections={filteredConnections} showAll />
            </div>
        </div>
    );
};

export default Connections;