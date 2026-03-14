import React from 'react';
import { IconType } from 'react-icons';
import './StatsCard.scss';

interface StatsCardProps {
    title: string;
    value: string | number;
    icon: IconType;
    color: string;
    change?: string;
    percent?: string;
    subValue?: string;
}

const StatsCard: React.FC<StatsCardProps> = ({
    title,
    value,
    icon: Icon,
    color,
    change,
    percent,
    subValue
}) => {
    return (
        <div className="stats-card">
            <div className="stats-card__header">
                <div className="stats-card__title">{title}</div>
                <div className="stats-card__icon-wrapper" style={{ backgroundColor: `${color}20` }}>
                    <Icon className="stats-card__icon" style={{ color }} />
                </div>
            </div>

            <div className="stats-card__value">{value}</div>

            <div className="stats-card__footer">
                {change && (
                    <span className="stats-card__change stats-card__change--positive">
                        {change}
                    </span>
                )}
                {percent && (
                    <span className="stats-card__percent">{percent}</span>
                )}
                {subValue && (
                    <span className="stats-card__sub-value">{subValue}</span>
                )}
            </div>
        </div>
    );
};

export default StatsCard;