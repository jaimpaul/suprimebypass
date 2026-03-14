import React, { useState, useEffect } from 'react';
import { useSelector, useDispatch } from 'react-redux';
import { RootState } from '../store';
import { settingsActions } from '../store';
import { AppSettings } from '../../shared/types';
import {
    FaCog,
    FaGlobe,
    FaBell,
    FaDesktop,
    FaDatabase,
    FaShieldAlt,
    FaSave,
    FaRedo,
    FaTrash,
    FaDownload,
    FaUpload
} from 'react-icons/fa';
import './Settings.scss';

const Settings: React.FC = () => {
    const dispatch = useDispatch();
    const settings = useSelector((state: RootState) => state.settings);
    const [localSettings, setLocalSettings] = useState<AppSettings>(settings);
    const [isSaving, setIsSaving] = useState(false);
    const [isResetting, setIsResetting] = useState(false);

    useEffect(() => {
        setLocalSettings(settings);
    }, [settings]);

    const handleSave = async () => {
        setIsSaving(true);
        // Сохраняем настройки
        dispatch(settingsActions.update(localSettings));
        localStorage.setItem('settings', JSON.stringify(localSettings));
        
        // Отправляем настройки в движок
        if (window.electronAPI) {
            await window.electronAPI.updateSettings(localSettings);
        }
        
        setTimeout(() => setIsSaving(false), 500);
    };

    const handleReset = () => {
        setIsResetting(true);
        const defaultSettings: AppSettings = {
            autoStart: false,
            minimizeToTray: true,
            darkMode: true,
            language: 'ru',
            logLevel: 'info',
            statsInterval: 1000,
            packetBufferSize: 100,
            connectionBufferSize: 1000
        };
        setLocalSettings(defaultSettings);
        setTimeout(() => setIsResetting(false), 500);
    };

    const handleExport = () => {
        const dataStr = JSON.stringify(localSettings, null, 2);
        const dataUri = 'data:application/json;charset=utf-8,'+ encodeURIComponent(dataStr);
        
        const exportFileDefaultName = `supreme-bypass-settings-${new Date().toISOString().slice(0,10)}.json`;
        
        const linkElement = document.createElement('a');
        linkElement.setAttribute('href', dataUri);
        linkElement.setAttribute('download', exportFileDefaultName);
        linkElement.click();
    };

    const handleImport = (event: React.ChangeEvent<HTMLInputElement>) => {
        const file = event.target.files?.[0];
        if (!file) return;

        const reader = new FileReader();
        reader.onload = (e) => {
            try {
                const imported = JSON.parse(e.target?.result as string);
                setLocalSettings(prev => ({ ...prev, ...imported }));
            } catch (error) {
                console.error('Failed to import settings:', error);
            }
        };
        reader.readAsText(file);
    };

    return (
        <div className="settings-page">
            <div className="settings-page__header">
                <h1 className="settings-page__title">
                    <FaCog className="settings-page__title-icon" />
                    Настройки
                </h1>

                <div className="settings-page__actions">
                    <button 
                        className="settings-page__button settings-page__button--export"
                        onClick={handleExport}
                    >
                        <FaDownload />
                        <span>Экспорт</span>
                    </button>

                    <label className="settings-page__button settings-page__button--import">
                        <FaUpload />
                        <span>Импорт</span>
                        <input
                            type="file"
                            accept=".json"
                            onChange={handleImport}
                            style={{ display: 'none' }}
                        />
                    </label>

                    <button 
                        className="settings-page__button settings-page__button--reset"
                        onClick={handleReset}
                        disabled={isResetting}
                    >
                        <FaRedo className={isResetting ? 'spinning' : ''} />
                        <span>Сброс</span>
                    </button>

                    <button 
                        className="settings-page__button settings-page__button--save"
                        onClick={handleSave}
                        disabled={isSaving}
                    >
                        <FaSave />
                        <span>{isSaving ? 'Сохранение...' : 'Сохранить'}</span>
                    </button>
                </div>
            </div>

            <div className="settings-page__grid">
                {/* Основные настройки */}
                <div className="settings-section">
                    <div className="settings-section__header">
                        <FaGlobe className="settings-section__icon" />
                        <h2>Основные</h2>
                    </div>

                    <div className="settings-section__content">
                        <div className="settings-item">
                            <div className="settings-item__info">
                                <div className="settings-item__label">Автозапуск</div>
                                <div className="settings-item__description">
                                    Запускать обход автоматически при старте программы
                                </div>
                            </div>
                            <label className="settings-item__toggle">
                                <input
                                    type="checkbox"
                                    checked={localSettings.autoStart}
                                    onChange={(e) => setLocalSettings({
                                        ...localSettings,
                                        autoStart: e.target.checked
                                    })}
                                />
                                <span className="settings-item__slider"></span>
                            </label>
                        </div>

                        <div className="settings-item">
                            <div className="settings-item__info">
                                <div className="settings-item__label">Сворачивать в трей</div>
                                <div className="settings-item__description">
                                    При закрытии окна сворачивать программу в системный трей
                                </div>
                            </div>
                            <label className="settings-item__toggle">
                                <input
                                    type="checkbox"
                                    checked={localSettings.minimizeToTray}
                                    onChange={(e) => setLocalSettings({
                                        ...localSettings,
                                        minimizeToTray: e.target.checked
                                    })}
                                />
                                <span className="settings-item__slider"></span>
                            </label>
                        </div>

                        <div className="settings-item">
                            <div className="settings-item__info">
                                <div className="settings-item__label">Темная тема</div>
                                <div className="settings-item__description">
                                    Использовать темную цветовую схему
                                </div>
                            </div>
                            <label className="settings-item__toggle">
                                <input
                                    type="checkbox"
                                    checked={localSettings.darkMode}
                                    onChange={(e) => setLocalSettings({
                                        ...localSettings,
                                        darkMode: e.target.checked
                                    })}
                                />
                                <span className="settings-item__slider"></span>
                            </label>
                        </div>

                        <div className="settings-item">
                            <div className="settings-item__info">
                                <div className="settings-item__label">Язык интерфейса</div>
                                <div className="settings-item__description">
                                    Выберите язык отображения
                                </div>
                            </div>
                            <select
                                className="settings-item__select"
                                value={localSettings.language}
                                onChange={(e) => setLocalSettings({
                                    ...localSettings,
                                    language: e.target.value as 'ru' | 'en'
                                })}
                            >
                                <option value="ru">Русский</option>
                                <option value="en">English</option>
                            </select>
                        </div>
                    </div>
                </div>

                {/* Настройки логирования */}
                <div className="settings-section">
                    <div className="settings-section__header">
                        <FaBell className="settings-section__icon" />
                        <h2>Логирование</h2>
                    </div>

                    <div className="settings-section__content">
                        <div className="settings-item">
                            <div className="settings-item__info">
                                <div className="settings-item__label">Уровень логирования</div>
                                <div className="settings-item__description">
                                    Детализация записей в лог
                                </div>
                            </div>
                            <select
                                className="settings-item__select"
                                value={localSettings.logLevel}
                                onChange={(e) => setLocalSettings({
                                    ...localSettings,
                                    logLevel: e.target.value as 'debug' | 'info' | 'warn' | 'error'
                                })}
                            >
                                <option value="debug">Debug (все)</option>
                                <option value="info">Info</option>
                                <option value="warn">Warn</option>
                                <option value="error">Error</option>
                            </select>
                        </div>

                        <div className="settings-item">
                            <div className="settings-item__info">
                                <div className="settings-item__label">Интервал статистики</div>
                                <div className="settings-item__description">
                                    Частота обновления статистики (мс)
                                </div>
                            </div>
                            <input
                                type="number"
                                className="settings-item__input"
                                min="100"
                                max="10000"
                                step="100"
                                value={localSettings.statsInterval}
                                onChange={(e) => setLocalSettings({
                                    ...localSettings,
                                    statsInterval: parseInt(e.target.value)
                                })}
                            />
                        </div>
                    </div>
                </div>

                {/* Настройки производительности */}
                <div className="settings-section">
                    <div className="settings-section__header">
                        <FaDatabase className="settings-section__icon" />
                        <h2>Производительность</h2>
                    </div>

                    <div className="settings-section__content">
                        <div className="settings-item">
                            <div className="settings-item__info">
                                <div className="settings-item__label">Буфер пакетов</div>
                                <div className="settings-item__description">
                                    Количество пакетов в истории
                                </div>
                            </div>
                            <input
                                type="number"
                                className="settings-item__input"
                                min="10"
                                max="1000"
                                value={localSettings.packetBufferSize}
                                onChange={(e) => setLocalSettings({
                                    ...localSettings,
                                    packetBufferSize: parseInt(e.target.value)
                                })}
                            />
                        </div>

                        <div className="settings-item">
                            <div className="settings-item__info">
                                <div className="settings-item__label">Буфер соединений</div>
                                <div className="settings-item__description">
                                    Максимальное количество отслеживаемых соединений
                                </div>
                            </div>
                            <input
                                type="number"
                                className="settings-item__input"
                                min="100"
                                max="10000"
                                value={localSettings.connectionBufferSize}
                                onChange={(e) => setLocalSettings({
                                    ...localSettings,
                                    connectionBufferSize: parseInt(e.target.value)
                                })}
                            />
                        </div>
                    </div>
                </div>

                {/* Настройки безопасности */}
                <div className="settings-section">
                    <div className="settings-section__header">
                        <FaShieldAlt className="settings-section__icon" />
                        <h2>Безопасность</h2>
                    </div>

                    <div className="settings-section__content">
                        <div className="settings-item">
                            <div className="settings-item__info">
                                <div className="settings-item__label">Проверка обновлений</div>
                                <div className="settings-item__description">
                                    Автоматически проверять наличие обновлений
                                </div>
                            </div>
                            <label className="settings-item__toggle">
                                <input
                                    type="checkbox"
                                    checked={true}
                                    onChange={() => {}}
                                />
                                <span className="settings-item__slider"></span>
                            </label>
                        </div>

                        <div className="settings-item">
                            <div className="settings-item__info">
                                <div className="settings-item__label">Анонимная статистика</div>
                                <div className="settings-item__description">
                                    Отправлять анонимные данные об использовании
                                </div>
                            </div>
                            <label className="settings-item__toggle">
                                <input
                                    type="checkbox"
                                    checked={false}
                                    onChange={() => {}}
                                />
                                <span className="settings-item__slider"></span>
                            </label>
                        </div>
                    </div>
                </div>
            </div>

            <div className="settings-page__footer">
                <button 
                    className="settings-page__footer-button"
                    onClick={() => {
                        if (window.electronAPI) {
                            window.electronAPI.openLogsFolder();
                        }
                    }}
                >
                    <FaFolder />
                    <span>Открыть папку с логами</span>
                </button>

                <button 
                    className="settings-page__footer-button"
                    onClick={() => {
                        if (window.electronAPI) {
                            window.electronAPI.clearCache();
                        }
                    }}
                >
                    <FaTrash />
                    <span>Очистить кэш</span>
                </button>
            </div>
        </div>
    );
};

export default Settings;