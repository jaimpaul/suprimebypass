import React, { useState } from 'react';
import { useSelector, useDispatch } from 'react-redux';
import { RootState } from '../store';
import { strategiesActions } from '../store';
import { StrategyType } from '../../shared/types';
import { 
    FaShieldAlt, 
    FaSlidersH, 
    FaInfoCircle, 
    FaCheck,
    FaPlay,
    FaPause,
    FaCog,
    FaChartLine
} from 'react-icons/fa';
import './Strategies.scss';

interface StrategyDetail {
    type: StrategyType;
    name: string;
    description: string;
    longDescription: string;
    parameters: Array<{
        name: string;
        type: 'number' | 'boolean' | 'string';
        default: string;
        min?: number;
        max?: number;
        description: string;
    }>;
    compatibleProviders: string[];
    effectiveness: {
        ростелеком: number;
        мтс: number;
        билайн: number;
        теле2: number;
        мегафон: number;
        домру: number;
    };
}

const strategyDetails: StrategyDetail[] = [
    {
        type: StrategyType.ALT1_SPLIT,
        name: 'ALT1 - Split + Case',
        description: 'Фрагментация TCP сегментов + изменение регистра Host:',
        longDescription: 'Базовая стратегия, которая разбивает TCP сегменты на мелкие части и изменяет регистр заголовка Host:. Эффективна против большинства DPI систем, особенно хорошо работает на МТС и Мегафоне.',
        parameters: [
            {
                name: 'fragment_size',
                type: 'number',
                default: '40',
                min: 20,
                max: 200,
                description: 'Размер фрагмента в байтах'
            },
            {
                name: 'modify_host_case',
                type: 'boolean',
                default: 'true',
                description: 'Изменять регистр Host: заголовка'
            },
            {
                name: 'split_first_only',
                type: 'boolean',
                default: 'true',
                description: 'Фрагментировать только первый пакет'
            }
        ],
        compatibleProviders: ['МТС', 'Мегафон', 'Билайн'],
        effectiveness: {
            ростелеком: 65,
            мтс: 95,
            билайн: 75,
            теле2: 60,
            мегафон: 90,
            домру: 55
        }
    },
    {
        type: StrategyType.ALT2_TTL,
        name: 'ALT2 - TTL Modification',
        description: 'Модификация TTL для обхода DPI',
        longDescription: 'Изменяет Time To Live в IP заголовках. Эффективна против DPI, которые анализируют TTL для обнаружения обхода. Особенно хорошо работает на Tele2 и Дом.ru.',
        parameters: [
            {
                name: 'ttl_strategy',
                type: 'string',
                default: 'fixed',
                description: 'Стратегия изменения TTL (fixed/decrement/random/auto)'
            },
            {
                name: 'ttl_value',
                type: 'number',
                default: '3',
                min: 1,
                max: 255,
                description: 'Значение TTL'
            },
            {
                name: 'apply_to_all',
                type: 'boolean',
                default: 'false',
                description: 'Применять ко всем пакетам'
            }
        ],
        compatibleProviders: ['Tele2', 'Дом.ru', 'Ростелеком'],
        effectiveness: {
            ростелеком: 70,
            мтс: 45,
            билайн: 55,
            теле2: 95,
            мегафон: 50,
            домру: 90
        }
    },
    {
        type: StrategyType.ALT3_FAKE,
        name: 'ALT3 - Fake Segments',
        description: 'Добавление фейковых сегментов',
        longDescription: 'Добавляет искусственные пакеты для сбивания DPI. Создает множественные фейковые сегменты, которые запутывают системы анализа трафика. Особенно эффективна против Ростелекома.',
        parameters: [
            {
                name: 'fake_size',
                type: 'number',
                default: '32',
                min: 8,
                max: 256,
                description: 'Размер фейковых данных'
            },
            {
                name: 'fake_count',
                type: 'number',
                default: '2',
                min: 1,
                max: 10,
                description: 'Количество фейковых пакетов'
            },
            {
                name: 'multidisorder',
                type: 'boolean',
                default: 'true',
                description: 'Использовать множественное нарушение порядка'
            }
        ],
        compatibleProviders: ['Ростелеком', 'Дом.ru', 'Билайн'],
        effectiveness: {
            ростелеком: 95,
            мтс: 60,
            билайн: 70,
            теле2: 55,
            мегафон: 65,
            домру: 85
        }
    },
    {
        type: StrategyType.ALT4_AGGRESSIVE,
        name: 'ALT4 - Aggressive',
        description: 'Комбинированная агрессивная стратегия',
        longDescription: 'Самая мощная стратегия, применяющая одновременно фрагментацию, TTL модификацию, фейковые сегменты и изменение регистра. Обеспечивает максимальную эффективность против любых DPI, но может немного снижать скорость соединения.',
        parameters: [
            {
                name: 'use_fragmentation',
                type: 'boolean',
                default: 'true',
                description: 'Использовать фрагментацию'
            },
            {
                name: 'use_ttl',
                type: 'boolean',
                default: 'true',
                description: 'Использовать TTL модификацию'
            },
            {
                name: 'use_fake',
                type: 'boolean',
                default: 'true',
                description: 'Использовать фейковые сегменты'
            },
            {
                name: 'use_case_mod',
                type: 'boolean',
                default: 'true',
                description: 'Использовать изменение регистра'
            }
        ],
        compatibleProviders: ['Все провайдеры'],
        effectiveness: {
            ростелеком: 98,
            мтс: 97,
            билайн: 98,
            теле2: 96,
            мегафон: 97,
            домру: 98
        }
    },
    {
        type: StrategyType.ALT5_TLS,
        name: 'ALT5 - TLS Obfuscation',
        description: 'Обфускация TLS трафика',
        longDescription: 'Специализированная стратегия для TLS трафика. Обфусцирует SNI, разбивает TLS записи, добавляет padding. Эффективна против глубокого анализа TLS, особенно при блокировках по SNI.',
        parameters: [
            {
                name: 'obfuscate_sni',
                type: 'boolean',
                default: 'true',
                description: 'Обфусцировать SNI'
            },
            {
                name: 'split_records',
                type: 'boolean',
                default: 'true',
                description: 'Разбивать TLS записи'
            },
            {
                name: 'add_padding',
                type: 'boolean',
                default: 'true',
                description: 'Добавлять padding'
            },
            {
                name: 'max_record_size',
                type: 'number',
                default: '256',
                min: 64,
                max: 1024,
                description: 'Максимальный размер TLS записи'
            }
        ],
        compatibleProviders: ['Все провайдеры'],
        effectiveness: {
            ростелеком: 85,
            мтс: 88,
            билайн: 87,
            теле2: 86,
            мегафон: 85,
            домру: 84
        }
    }
];

const Strategies: React.FC = () => {
    const dispatch = useDispatch();
    const activeStrategy = useSelector((state: RootState) => state.activeStrategy);
    const provider = useSelector((state: RootState) => state.provider);
    const [selectedStrategy, setSelectedStrategy] = useState<StrategyType | null>(null);
    const [parameters, setParameters] = useState<Record<string, Record<string, any>>>({});

    const handleSelectStrategy = (type: StrategyType) => {
        setSelectedStrategy(type);
    };

    const handleActivateStrategy = (type: StrategyType) => {
        dispatch(strategiesActions.setActive(type));
    };

    const handleParameterChange = (strategyType: StrategyType, paramName: string, value: any) => {
        setParameters(prev => ({
            ...prev,
            [strategyType]: {
                ...(prev[strategyType] || {}),
                [paramName]: value
            }
        }));
    };

    const getRecommendedStrategy = (): StrategyType | null => {
        if (!provider?.name) return null;
        
        const providerLower = provider.name.toLowerCase();
        
        if (providerLower.includes('теле2') || providerLower.includes('tele2')) {
            return StrategyType.ALT2_TTL;
        } else if (providerLower.includes('ростелеком')) {
            return StrategyType.ALT3_FAKE;
        } else if (providerLower.includes('мтс')) {
            return StrategyType.ALT1_SPLIT;
        } else if (providerLower.includes('билайн')) {
            return StrategyType.ALT4_AGGRESSIVE;
        } else if (providerLower.includes('мегафон')) {
            return StrategyType.ALT1_SPLIT;
        } else if (providerLower.includes('дом') || providerLower.includes('дом.ru')) {
            return StrategyType.ALT2_TTL;
        }
        
        return StrategyType.ALT4_AGGRESSIVE; // Универсальная
    };

    const recommendedStrategy = getRecommendedStrategy();

    return (
        <div className="strategies-page">
            <div className="strategies-page__header">
                <h1 className="strategies-page__title">
                    <FaShieldAlt className="strategies-page__title-icon" />
                    Стратегии обхода
                </h1>

                {recommendedStrategy !== null && (
                    <div className="strategies-page__recommendation">
                        <FaInfoCircle />
                        <span>
                            Рекомендуемая стратегия для {provider?.name}: {
                                strategyDetails.find(s => s.type === recommendedStrategy)?.name
                            }
                        </span>
                    </div>
                )}
            </div>

            <div className="strategies-page__grid">
                {/* Список стратегий */}
                <div className="strategies-page__list">
                    {strategyDetails.map(strategy => (
                        <div
                            key={strategy.type}
                            className={`strategy-card ${selectedStrategy === strategy.type ? 'selected' : ''} 
                                ${activeStrategy === strategy.type ? 'active' : ''}`}
                            onClick={() => handleSelectStrategy(strategy.type)}
                        >
                            <div className="strategy-card__header">
                                <div className="strategy-card__title">
                                    <h3>{strategy.name}</h3>
                                    {activeStrategy === strategy.type && (
                                        <span className="strategy-card__active-badge">
                                            <FaCheck /> Активна
                                        </span>
                                    )}
                                    {recommendedStrategy === strategy.type && (
                                        <span className="strategy-card__recommended-badge">
                                            Рекомендуется
                                        </span>
                                    )}
                                </div>
                                <p className="strategy-card__description">
                                    {strategy.description}
                                </p>
                            </div>

                            <div className="strategy-card__providers">
                                {strategy.compatibleProviders.map(provider => (
                                    <span key={provider} className="strategy-card__provider">
                                        {provider}
                                    </span>
                                ))}
                            </div>

                            <div className="strategy-card__effectiveness">
                                <div className="strategy-card__effectiveness-item">
                                    <span>Ростелеком</span>
                                    <div className="strategy-card__effectiveness-bar">
                                        <div 
                                            className="strategy-card__effectiveness-fill"
                                            style={{ width: `${strategy.effectiveness.ростелеком}%` }}
                                        />
                                    </div>
                                    <span>{strategy.effectiveness.ростелеком}%</span>
                                </div>
                                <div className="strategy-card__effectiveness-item">
                                    <span>МТС</span>
                                    <div className="strategy-card__effectiveness-bar">
                                        <div 
                                            className="strategy-card__effectiveness-fill"
                                            style={{ width: `${strategy.effectiveness.мтс}%` }}
                                        />
                                    </div>
                                    <span>{strategy.effectiveness.мтс}%</span>
                                </div>
                                <div className="strategy-card__effectiveness-item">
                                    <span>Билайн</span>
                                    <div className="strategy-card__effectiveness-bar">
                                        <div 
                                            className="strategy-card__effectiveness-fill"
                                            style={{ width: `${strategy.effectiveness.билайн}%` }}
                                        />
                                    </div>
                                    <span>{strategy.effectiveness.билайн}%</span>
                                </div>
                            </div>

                            <div className="strategy-card__actions">
                                <button
                                    className="strategy-card__select-btn"
                                    onClick={(e) => {
                                        e.stopPropagation();
                                        handleActivateStrategy(strategy.type);
                                    }}
                                >
                                    <FaPlay />
                                    <span>Активировать</span>
                                </button>
                            </div>
                        </div>
                    ))}
                </div>

                {/* Панель параметров */}
                {selectedStrategy !== null && (
                    <div className="strategies-page__details">
                        <div className="strategy-details">
                            <div className="strategy-details__header">
                                <h2>{strategyDetails.find(s => s.type === selectedStrategy)?.name}</h2>
                                <button 
                                    className="strategy-details__close"
                                    onClick={() => setSelectedStrategy(null)}
                                >
                                    ✕
                                </button>
                            </div>

                            <p className="strategy-details__description">
                                {strategyDetails.find(s => s.type === selectedStrategy)?.longDescription}
                            </p>

                            <div className="strategy-details__parameters">
                                <h3>
                                    <FaCog />
                                    Параметры стратегии
                                </h3>

                                {strategyDetails
                                    .find(s => s.type === selectedStrategy)
                                    ?.parameters.map(param => (
                                        <div key={param.name} className="strategy-details__parameter">
                                            <label>
                                                {param.name}
                                                <span className="strategy-details__parameter-desc">
                                                    {param.description}
                                                </span>
                                            </label>

                                            {param.type === 'boolean' ? (
                                                <label className="strategy-details__checkbox">
                                                    <input
                                                        type="checkbox"
                                                        checked={parameters[selectedStrategy]?.[param.name] ?? param.default === 'true'}
                                                        onChange={(e) => handleParameterChange(
                                                            selectedStrategy,
                                                            param.name,
                                                            e.target.checked
                                                        )}
                                                    />
                                                    <span>Включено</span>
                                                </label>
                                            ) : param.type === 'number' ? (
                                                <div className="strategy-details__number-input">
                                                    <input
                                                        type="range"
                                                        min={param.min}
                                                        max={param.max}
                                                        value={parameters[selectedStrategy]?.[param.name] ?? param.default}
                                                        onChange={(e) => handleParameterChange(
                                                            selectedStrategy,
                                                            param.name,
                                                            parseInt(e.target.value)
                                                        )}
                                                    />
                                                    <span className="strategy-details__number-value">
                                                        {parameters[selectedStrategy]?.[param.name] ?? param.default}
                                                    </span>
                                                </div>
                                            ) : (
                                                <select
                                                    value={parameters[selectedStrategy]?.[param.name] ?? param.default}
                                                    onChange={(e) => handleParameterChange(
                                                        selectedStrategy,
                                                        param.name,
                                                        e.target.value
                                                    )}
                                                >
                                                    <option value="fixed">fixed</option>
                                                    <option value="decrement">decrement</option>
                                                    <option value="random">random</option>
                                                    <option value="auto">auto</option>
                                                </select>
                                            )}
                                        </div>
                                    ))}
                            </div>

                            <div className="strategy-details__compatibility">
                                <h3>
                                    <FaChartLine />
                                    Совместимость с провайдерами
                                </h3>
                                <div className="strategy-details__compatibility-grid">
                                    {Object.entries(strategyDetails.find(s => s.type === selectedStrategy)?.effectiveness || {})
                                        .map(([provider, value]) => (
                                            <div key={provider} className="strategy-details__compatibility-item">
                                                <span className="strategy-details__compatibility-provider">
                                                    {provider}
                                                </span>
                                                <div className="strategy-details__compatibility-bar">
                                                    <div 
                                                        className="strategy-details__compatibility-fill"
                                                        style={{ width: `${value}%` }}
                                                    />
                                                </div>
                                                <span className="strategy-details__compatibility-value">
                                                    {value}%
                                                </span>
                                            </div>
                                        ))}
                                </div>
                            </div>

                            <button
                                className="strategy-details__activate-btn"
                                onClick={() => handleActivateStrategy(selectedStrategy)}
                            >
                                <FaPlay />
                                <span>Активировать эту стратегию</span>
                            </button>
                        </div>
                    </div>
                )}
            </div>
        </div>
    );
};

export default Strategies;