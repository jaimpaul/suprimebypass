import React, { useEffect, useState } from 'react';
import { useDispatch, useSelector } from 'react-redux';
import { HashRouter, Routes, Route, Navigate } from 'react-router-dom';
import { ThemeProvider } from './contexts/ThemeContext';
import { IPCProvider } from './contexts/IPCContext';
import Layout from './components/Layout/Layout';
import Dashboard from './pages/Dashboard';
import Connections from './pages/Connections';
import Strategies from './pages/Strategies';
import Settings from './pages/Settings';
import Logs from './pages/Logs';
import About from './pages/About';
import './App.scss';

const App: React.FC = () => {
    const dispatch = useDispatch();
    const [initialized, setInitialized] = useState(false);

    useEffect(() => {
        // Инициализация приложения
        const init = async () => {
            console.log('[App] Initializing...');
            
            // Проверяем IPC связь
            if (window.electronAPI) {
                console.log('[App] IPC available:', Object.keys(window.electronAPI));
                
                // Получаем информацию о провайдере
                try {
                    const provider = await window.electronAPI.detectProvider();
                    console.log('[App] Provider:', provider);
                    dispatch({ type: 'provider/set', payload: provider });
                } catch (error) {
                    console.error('[App] Failed to detect provider:', error);
                }

                // Получаем статистику
                const statsInterval = setInterval(async () => {
                    try {
                        const stats = await window.electronAPI.getStats();
                        dispatch({ type: 'stats/update', payload: stats });
                    } catch (error) {
                        console.error('[App] Failed to get stats:', error);
                    }
                }, 1000);

                return () => clearInterval(statsInterval);
            } else {
                console.error('[App] IPC not available');
            }

            setInitialized(true);
        };

        init();

        // Обработка ошибок
        window.addEventListener('error', (event) => {
            console.error('[App] Global error:', event.error);
        });

        window.addEventListener('unhandledrejection', (event) => {
            console.error('[App] Unhandled rejection:', event.reason);
        });
    }, []);

    if (!initialized) {
        return (
            <div className="loading-screen">
                <div className="spinner"></div>
                <div className="loading-text">Загрузка Supreme Bypass...</div>
            </div>
        );
    }

    return (
        <ThemeProvider>
            <IPCProvider>
                <HashRouter>
                    <Layout>
                        <Routes>
                            <Route path="/" element={<Navigate to="/dashboard" replace />} />
                            <Route path="/dashboard" element={<Dashboard />} />
                            <Route path="/connections" element={<Connections />} />
                            <Route path="/strategies" element={<Strategies />} />
                            <Route path="/settings" element={<Settings />} />
                            <Route path="/logs" element={<Logs />} />
                            <Route path="/about" element={<About />} />
                        </Routes>
                    </Layout>
                </HashRouter>
            </IPCProvider>
        </ThemeProvider>
    );
};

export default App;