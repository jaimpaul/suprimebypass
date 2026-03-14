import React, { useState } from 'react';
import { useSelector } from 'react-redux';
import { RootState } from '../../store';
import { FaWindows, FaApple, FaLinux } from 'react-icons/fa';
import './TitleBar.scss';

const TitleBar: React.FC = () => {
    const [isMaximized, setIsMaximized] = useState(false);
    const engineRunning = useSelector((state: RootState) => state.engine);
    const stats = useSelector((state: RootState) => state.stats);

    const handleMinimize = () => {
        window.electronAPI?.minimizeWindow();
    };

    const handleMaximize = () => {
        window.electronAPI?.maximizeWindow();
        setIsMaximized(!isMaximized);
    };

    const handleClose = () => {
        window.electronAPI?.closeWindow();
    };

    // Определяем платформу
    const platform = navigator.platform.toLowerCase();
    const getPlatformIcon = () => {
        if (platform.includes('win')) return <FaWindows />;
        if (platform.includes('mac')) return <FaApple />;
        if (platform.includes('linux')) return <FaLinux />;
        return null;
    };

    return (
        <div className="title-bar">
            <div className="title-bar__drag-area">
                <div className="title-bar__logo">
                    <span className="title-bar__logo-icon">🚀</span>
                    <span className="title-bar__logo-text">Supreme Bypass</span>
                    {engineRunning && (
                        <span className="title-bar__badge">ACTIVE</span>
                    )}
                </div>

                {stats && (
                    <div className="title-bar__stats">
                        <div className="title-bar__stat">
                            <span className="title-bar__stat-label">PPS:</span>
                            <span className="title-bar__stat-value">{stats.packetsPerSecond}</span>
                        </div>
                        <div className="title-bar__stat">
                            <span className="title-bar__stat-label">Скорость:</span>
                            <span className="title-bar__stat-value">
                                {(stats.bytesPerSecond / 1024 / 1024).toFixed(1)} MB/s
                            </span>
                        </div>
                    </div>
                )}
            </div>

            <div className="title-bar__controls">
                <div className="title-bar__platform-icon">
                    {getPlatformIcon()}
                </div>
                <button 
                    className="title-bar__button" 
                    onClick={handleMinimize}
                    title="Свернуть"
                >
                    ─
                </button>
                <button 
                    className="title-bar__button" 
                    onClick={handleMaximize}
                    title={isMaximized ? "Восстановить" : "Развернуть"}
                >
                    {isMaximized ? '❐' : '□'}
                </button>
                <button 
                    className="title-bar__button title-bar__button--close" 
                    onClick={handleClose}
                    title="Закрыть"
                >
                    ✕
                </button>
            </div>
        </div>
    );
};

export default TitleBar;