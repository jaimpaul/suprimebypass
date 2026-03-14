import React, { useState, useEffect, useRef } from 'react';
import { useSelector, useDispatch } from 'react-redux';
import { RootState } from '../store';
import { logsActions } from '../store';
import {
    FaHistory,
    FaSearch,
    FaFilter,
    FaDownload,
    FaTrash,
    FaPause,
    FaPlay,
    FaBug,
    FaInfoCircle,
    FaExclamationTriangle,
    FaExclamationCircle
} from 'react-icons/fa';
import './Logs.scss';

const Logs: React.FC = () => {
    const dispatch = useDispatch();
    const logs = useSelector((state: RootState) => state.logs);
    const [searchTerm, setSearchTerm] = useState('');
    const [filterLevel, setFilterLevel] = useState<string>('all');
    const [autoScroll, setAutoScroll] = useState(true);
    const [paused, setPaused] = useState(false);
    const logsContainerRef = useRef<HTMLDivElement>(null);

    useEffect(() => {
        if (autoScroll && !paused && logsContainerRef.current) {
            logsContainerRef.current.scrollTop = logsContainerRef.current.scrollHeight;
        }
    }, [logs, autoScroll, paused]);

    const filteredLogs = logs.filter(log => {
        const matchesSearch = searchTerm === '' || 
            log.message.toLowerCase().includes(searchTerm.toLowerCase()) ||
            log.source.toLowerCase().includes(searchTerm.toLowerCase());
        
        const matchesLevel = filterLevel === 'all' || log.level === filterLevel;
        
        return matchesSearch && matchesLevel;
    });

    const getLevelIcon = (level: string) => {
        switch (level) {
            case 'debug':
                return <FaBug className="log-item__level-icon log-item__level-icon--debug" />;
            case 'info':
                return <FaInfoCircle className="log-item__level-icon log-item__level-icon--info" />;
            case 'warn':
                return <FaExclamationTriangle className="log-item__level-icon log-item__level-icon--warn" />;
            case 'error':
                return <FaExclamationCircle className="log-item__level-icon log-item__level-icon--error" />;
            default:
                return null;
        }
    };

    const formatTimestamp = (timestamp: number): string => {
        const date = new Date(timestamp);
        return date.toLocaleTimeString('ru-RU', {
            hour: '2-digit',
            minute: '2-digit',
            second: '2-digit',
            millisecond: '2-digit'
        });
    };

    const handleClearLogs = () => {
        dispatch(logsActions.clear());
    };

    const handleExportLogs = () => {
        const logText = filteredLogs.map(log => 
            `[${formatTimestamp(log.timestamp)}] [${log.level.toUpperCase()}] [${log.source}] ${log.message}`
        ).join('\n');

        const blob = new Blob([logText], { type: 'text/plain' });
        const url = URL.createObjectURL(blob);
        const a = document.createElement('a');
        a.href = url;
        a.download = `supreme-bypass-logs-${new Date().toISOString().slice(0, 19).replace(/:/g, '-')}.txt`;
        a.click();
        URL.revokeObjectURL(url);
    };

    return (
        <div className="logs-page">
            <div className="logs-page__header">
                <h1 className="logs-page__title">
                    <FaHistory className="logs-page__title-icon" />
                    Логи системы
                </h1>

                <div className="logs-page__stats">
                    <div className="logs-page__stat">
                        <span className="logs-page__stat-label">Всего записей:</span>
                        <span className="logs-page__stat-value">{logs.length}</span>
                    </div>
                    <div className="logs-page__stat">
                        <span className="logs-page__stat-label">Отфильтровано:</span>
                        <span className="logs-page__stat-value">{filteredLogs.length}</span>
                    </div>
                </div>
            </div>

            <div className="logs-page__toolbar">
                <div className="logs-page__search">
                    <FaSearch className="logs-page__search-icon" />
                    <input
                        type="text"
                        placeholder="Поиск в логах..."
                        value={searchTerm}
                        onChange={(e) => setSearchTerm(e.target.value)}
                        className="logs-page__search-input"
                    />
                </div>

                <div className="logs-page__filter">
                    <FaFilter className="logs-page__filter-icon" />
                    <select
                        value={filterLevel}
                        onChange={(e) => setFilterLevel(e.target.value)}
                        className="logs-page__filter-select"
                    >
                        <option value="all">Все уровни</option>
                        <option value="debug">Debug</option>
                        <option value="info">Info</option>
                        <option value="warn">Warn</option>
                        <option value="error">Error</option>
                    </select>
                </div>

                <button
                    className={`logs-page__button ${paused ? 'active' : ''}`}
                    onClick={() => setPaused(!paused)}
                    title={paused ? 'Возобновить' : 'Пауза'}
                >
                    {paused ? <FaPlay /> : <FaPause />}
                </button>

                <button
                    className="logs-page__button"
                    onClick={handleClearLogs}
                    title="Очистить логи"
                >
                    <FaTrash />
                </button>

                <button
                    className="logs-page__button logs-page__button--export"
                    onClick={handleExportLogs}
                    title="Экспорт логов"
                >
                    <FaDownload />
                </button>
            </div>

            <div 
                className="logs-page__content"
                ref={logsContainerRef}
            >
                {filteredLogs.length === 0 ? (
                    <div className="logs-page__empty">
                        <div className="logs-page__empty-icon">📝</div>
                        <div className="logs-page__empty-text">Логи отсутствуют</div>
                    </div>
                ) : (
                    filteredLogs.map((log, index) => (
                        <div key={index} className={`log-item log-item--${log.level}`}>
                            <div className="log-item__timestamp">
                                {formatTimestamp(log.timestamp)}
                            </div>
                            <div className="log-item__level">
                                {getLevelIcon(log.level)}
                                <span>{log.level.toUpperCase()}</span>
                            </div>
                            <div className="log-item__source">
                                [{log.source}]
                            </div>
                            <div className="log-item__message">
                                {log.message}
                            </div>
                        </div>
                    ))
                )}
            </div>

            <div className="logs-page__footer">
                <label className="logs-page__autoscroll">
                    <input
                        type="checkbox"
                        checked={autoScroll}
                        onChange={(e) => setAutoScroll(e.target.checked)}
                    />
                    <span>Автопрокрутка</span>
                </label>
            </div>
        </div>
    );
};

export default Logs;