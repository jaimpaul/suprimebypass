import React, { useState } from 'react';
import { useSelector, useDispatch } from 'react-redux';
import { RootState } from '../../store';
import { strategiesActions } from '../../store';
import { StrategyType } from '../../../shared/types';
import { FaChevronDown, FaCheck } from 'react-icons/fa';
import './StrategySelector.scss';

const StrategySelector: React.FC = () => {
    const dispatch = useDispatch();
    const strategies = useSelector((state: RootState) => state.strategies);
    const [isOpen, setIsOpen] = useState(false);

    const getStrategyInfo = (type: StrategyType): { name: string; description: string } => {
        switch (type) {
            case StrategyType.ALT1_SPLIT:
                return {
                    name: 'ALT1 - Split + Case',
                    description: 'Фрагментация + изменение регистра Host:'
                };
            case StrategyType.ALT2_TTL:
                return {
                    name: 'ALT2 - TTL Modification',
                    description: 'Модификация TTL для обхода DPI'
                };
            case StrategyType.ALT3_FAKE:
                return {
                    name: 'ALT3 - Fake Segments',
                    description: 'Добавление фейковых сегментов'
                };
            case StrategyType.ALT4_AGGRESSIVE:
                return {
                    name: 'ALT4 - Aggressive',
                    description: 'Комбинированная агрессивная стратегия'
                };
            case StrategyType.ALT5_TLS:
                return {
                    name: 'ALT5 - TLS Obfuscation',
                    description: 'Обфускация TLS трафика'
                };
            default:
                return {
                    name: 'Unknown',
                    description: ''
                };
        }
    };

    const activeStrategy = strategies.find(s => s.isActive);
    const activeInfo = activeStrategy ? getStrategyInfo(activeStrategy.type) : null;

    return (
        <div className="strategy-selector">
            <button 
                className="strategy-selector__button"
                onClick={() => setIsOpen(!isOpen)}
            >
                <div className="strategy-selector__info">
                    <span className="strategy-selector__name">
                        {activeInfo?.name || 'Выберите стратегию'}
                    </span>
                    <span className="strategy-selector__description">
                        {activeInfo?.description}
                    </span>
                </div>
                <FaChevronDown className={`strategy-selector__arrow ${isOpen ? 'open' : ''}`} />
            </button>

            {isOpen && (
                <div className="strategy-selector__dropdown">
                    {strategies.map(strategy => {
                        const info = getStrategyInfo(strategy.type);
                        return (
                            <button
                                key={strategy.type}
                                className={`strategy-selector__option ${strategy.isActive ? 'active' : ''}`}
                                onClick={() => {
                                    dispatch(strategiesActions.setActive(strategy.type));
                                    setIsOpen(false);
                                }}
                            >
                                <div className="strategy-selector__option-info">
                                    <span className="strategy-selector__option-name">
                                        {info.name}
                                    </span>
                                    <span className="strategy-selector__option-description">
                                        {info.description}
                                    </span>
                                </div>
                                {strategy.isActive && <FaCheck className="strategy-selector__check" />}
                            </button>
                        );
                    })}
                </div>
            )}
        </div>
    );
};

export default StrategySelector;