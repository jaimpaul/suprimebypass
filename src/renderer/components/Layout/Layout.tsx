import React, { useState, useEffect } from 'react';
import { useSelector } from 'react-redux';
import { RootState } from '../../store';
import TitleBar from '../TitleBar/TitleBar';
import Sidebar from '../Sidebar/Sidebar';
import StatusBar from '../StatusBar/StatusBar';
import './Layout.scss';

interface LayoutProps {
    children: React.ReactNode;
}

const Layout: React.FC<LayoutProps> = ({ children }) => {
    const [sidebarCollapsed, setSidebarCollapsed] = useState(false);
    const engineRunning = useSelector((state: RootState) => state.engine);
    const stats = useSelector((state: RootState) => state.stats);

    useEffect(() => {
        // Загружаем состояние сайдбара из localStorage
        const saved = localStorage.getItem('sidebarCollapsed');
        if (saved) {
            setSidebarCollapsed(JSON.parse(saved));
        }
    }, []);

    const toggleSidebar = () => {
        const newState = !sidebarCollapsed;
        setSidebarCollapsed(newState);
        localStorage.setItem('sidebarCollapsed', JSON.stringify(newState));
    };

    return (
        <div className={`layout ${engineRunning ? 'engine-running' : ''}`}>
            <TitleBar />
            
            <div className="layout__main">
                <Sidebar 
                    collapsed={sidebarCollapsed} 
                    onToggle={toggleSidebar}
                />
                
                <main className={`layout__content ${sidebarCollapsed ? 'expanded' : ''}`}>
                    <div className="layout__content-inner">
                        {children}
                    </div>
                </main>
            </div>

            <StatusBar />
        </div>
    );
};

export default Layout;