import React from 'react';
import { FaGithub, FaTelegram, FaEnvelope, FaGlobe, FaHeart } from 'react-icons/fa';
import './About.scss';

const About: React.FC = () => {
    return (
        <div className="about-page">
            <div className="about-page__header">
                <div className="about-page__logo">🚀</div>
                <h1 className="about-page__title">Supreme Bypass</h1>
                <div className="about-page__version">Версия 1.0.0</div>
                <div className="about-page__build">Build 2026.03.14</div>
            </div>

            <div className="about-page__content">
                <div className="about-page__section">
                    <h2>О программе</h2>
                    <p>
                        Supreme Bypass - профессиональный инструмент для обхода DPI 
                        (Deep Packet Inspection) и интернет-цензуры. Программа использует 
                        современные методы фрагментации пакетов, модификации TTL, 
                        добавления фейковых сегментов и обфускации TLS трафика.
                    </p>
                    <p>
                        Разработано с использованием современных технологий: 
                        C++ для высокопроизводительного ядра, Electron и React 
                        для красивого и отзывчивого интерфейса.
                    </p>
                </div>

                <div className="about-page__section">
                    <h2>Возможности</h2>
                    <ul className="about-page__features">
                        <li>✓ 5 стратегий обхода DPI (ALT1-ALT5)</li>
                        <li>✓ Автоматическое определение провайдера</li>
                        <li>✓ Мониторинг трафика в реальном времени</li>
                        <li>✓ Детальная статистика соединений</li>
                        <li>✓ Система логирования с фильтрацией</li>
                        <li>✓ Гибкие настройки под любого провайдера</li>
                        <li>✓ Минимальное потребление ресурсов</li>
                        <li>✓ Автоматическое обновление стратегий</li>
                    </ul>
                </div>

                <div className="about-page__section">
                    <h2>Технические детали</h2>
                    <div className="about-page__tech">
                        <div className="about-page__tech-item">
                            <span className="about-page__tech-label">Ядро:</span>
                            <span className="about-page__tech-value">C++17, WinDivert</span>
                        </div>
                        <div className="about-page__tech-item">
                            <span className="about-page__tech-label">Интерфейс:</span>
                            <span className="about-page__tech-value">Electron 28, React 18, TypeScript</span>
                        </div>
                        <div className="about-page__tech-item">
                            <span className="about-page__tech-label">Сборка:</span>
                            <span className="about-page__tech-value">CMake, Webpack</span>
                        </div>
                        <div className="about-page__tech-item">
                            <span className="about-page__tech-label">Платформы:</span>
                            <span className="about-page__tech-value">Windows 10/11 (x64)</span>
                        </div>
                        <div className="about-page__tech-item">
                            <span className="about-page__tech-label">Лицензия:</span>
                            <span className="about-page__tech-value">MIT</span>
                        </div>
                    </div>
                </div>

                <div className="about-page__section">
                    <h2>Ссылки</h2>
                    <div className="about-page__links">
                        <a href="#" className="about-page__link">
                            <FaGithub />
                            <span>GitHub</span>
                        </a>
                        <a href="#" className="about-page__link">
                            <FaTelegram />
                            <span>Telegram</span>
                        </a>
                        <a href="#" className="about-page__link">
                            <FaEnvelope />
                            <span>Email</span>
                        </a>
                        <a href="#" className="about-page__link">
                            <FaGlobe />
                            <span>Website</span>
                        </a>
                    </div>
                </div>

                <div className="about-page__section">
                    <h2>Авторы</h2>
                    <p>
                        Разработка: Supreme Bypass Team<br />
                        Дизайн: UI/UX команда<br />
                        Тестирование: Community
                    </p>
                </div>

                <div className="about-page__footer">
                    <div className="about-page__copyright">
                        © 2026 Supreme Bypass. Все права защищены.
                    </div>
                    <div className="about-page__made-with">
                        Сделано с <FaHeart className="about-page__heart" /> для свободного интернета
                    </div>
                </div>
            </div>
        </div>
    );
};

export default About;