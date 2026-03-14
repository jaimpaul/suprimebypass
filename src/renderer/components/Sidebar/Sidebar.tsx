import React from 'react';
import { NavLink } from 'react-router-dom';
import { useSelector } from 'react-redux';
import { RootState } from '../../store';
import {
    FaTachometerAlt,
    FaNetworkWired,
    FaShieldAlt,
    FaCog,
    FaHistory,
    FaInfoCircle,
    FaChevronLeft,
    FaChevronRight
} from 'react-icons/fa';
import './Sidebar.scss';

interface SidebarProps {
    collapsed: boolean;
    onToggle: () => void;
}

const Sidebar: React.FC<SidebarProps> = ({ collapsed, onToggle }) => {
    const engineRunning = useSelector((state: RootState) => state.engine);
    const activeStrategy = useSelector((state: RootState) => state.activeStrategy);

    const menuItems = [
        { path: '/dashboard', icon: FaTachometerAlt, label: 'Дашборд' },
        { path: '/connections', icon: FaNetworkWired, label: 'Соединения' },
        { path: '/strategies', icon: FaShieldAlt, label: 'Стратегии', badge: activeStrategy },
        { path: '/logs', icon: FaHistory, label: 'Логи' },
        { path: '/settings', icon: FaCog, label: 'Настройки' },
        { path: '/about', icon: FaInfoCircle, label: 'О программе' }
    ];

    return (
        <aside className={`sidebar ${collapsed ? 'sidebar--collapsed' : ''}`}>
            <div className="sidebar__header">
                {!collapsed && (
                    <div className="sidebar__engine-status">
                        <div className={`status-dot ${engineRunning ? 'active' : ''}`} />
                        <span>{engineRunning ? 'Работает' : 'Остановлен'}</span>
                    </div>
                )}
                
                <button 
                    className="sidebar__toggle"
                    onClick={onToggle}
                    title={collapsed ? 'Развернуть' : 'Свернуть'}
                >
                    {collapsed ? <FaChevronRight /> : <FaChevronLeft />}
                </button>
            </div>

            <nav className="sidebar__nav">
                {menuItems.map(item => (
                    <NavLink
                        key={item.path}
                        to={item.path}
                        className={({ isActive }) => 
                            `sidebar__link ${isActive ? 'active' : ''}`
                        }
                    >
                        <item.icon className="sidebar__icon" />
                        {!collapsed && (
                            <>
                                <span className="sidebar__label">{item.label}</span>
                                {item.badge && (
                                    <span className="sidebar__badge">
                                        {typeof item.badge === 'number' ? item.badge : ''}
                                    </span>
                                )}
                            </>
                        )}
                    </NavLink>
                ))}
            </nav>

            {!collapsed && (
                <div className="sidebar__footer">
                    <div className="sidebar__version">
                        <div>Версия 1.0.0</div>
                        <div className="sidebar__build">Build 2026.03</div>
                    </div>
                </div>
            )}
        </aside>
    );
};

export default Sidebar;