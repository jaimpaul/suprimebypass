import { configureStore, createSlice, PayloadAction } from '@reduxjs/toolkit';
import { AppState, EngineStats, ProviderInfo, ConnectionInfo, PacketInfo, LogMessage, StrategyConfig, StrategyType, AppSettings } from '../../shared/types';

const initialState: AppState = {
    engineRunning: false,
    activeStrategy: null,
    provider: null,
    stats: null,
    connections: [],
    packets: [],
    logs: [],
    strategies: [],
    settings: {
        autoStart: false,
        minimizeToTray: true,
        darkMode: true,
        language: 'ru',
        logLevel: 'info',
        statsInterval: 1000,
        packetBufferSize: 100,
        connectionBufferSize: 1000
    }
};

// Slice для движка
const engineSlice = createSlice({
    name: 'engine',
    initialState: initialState.engineRunning,
    reducers: {
        setRunning: (state, action: PayloadAction<boolean>) => action.payload
    }
});

// Slice для провайдера
const providerSlice = createSlice({
    name: 'provider',
    initialState: initialState.provider,
    reducers: {
        set: (state, action: PayloadAction<ProviderInfo>) => action.payload
    }
});

// Slice для статистики
const statsSlice = createSlice({
    name: 'stats',
    initialState: initialState.stats,
    reducers: {
        update: (state, action: PayloadAction<EngineStats>) => action.payload
    }
});

// Slice для соединений
const connectionsSlice = createSlice({
    name: 'connections',
    initialState: initialState.connections,
    reducers: {
        add: (state, action: PayloadAction<ConnectionInfo>) => {
            state.unshift(action.payload);
            if (state.length > 1000) state.pop();
        },
        update: (state, action: PayloadAction<ConnectionInfo>) => {
            const index = state.findIndex(c => c.id === action.payload.id);
            if (index !== -1) state[index] = action.payload;
        },
        remove: (state, action: PayloadAction<string>) => {
            return state.filter(c => c.id !== action.payload);
        },
        clear: () => []
    }
});

// Slice для пакетов
const packetsSlice = createSlice({
    name: 'packets',
    initialState: initialState.packets,
    reducers: {
        add: (state, action: PayloadAction<PacketInfo>) => {
            state.unshift(action.payload);
            if (state.length > 100) state.pop();
        },
        clear: () => []
    }
});

// Slice для логов
const logsSlice = createSlice({
    name: 'logs',
    initialState: initialState.logs,
    reducers: {
        add: (state, action: PayloadAction<LogMessage>) => {
            state.push(action.payload);
            if (state.length > 1000) state.shift();
        },
        clear: () => []
    }
});

// Slice для стратегий
const strategiesSlice = createSlice({
    name: 'strategies',
    initialState: initialState.strategies,
    reducers: {
        setList: (state, action: PayloadAction<StrategyConfig[]>) => action.payload,
        setActive: (state, action: PayloadAction<StrategyType>) => {
            state.forEach(s => s.isActive = (s.type === action.payload));
        }
    }
});

// Slice для настроек
const settingsSlice = createSlice({
    name: 'settings',
    initialState: initialState.settings,
    reducers: {
        update: (state, action: PayloadAction<Partial<AppSettings>>) => ({
            ...state,
            ...action.payload
        })
    }
});

export const store = configureStore({
    reducer: {
        engine: engineSlice.reducer,
        provider: providerSlice.reducer,
        stats: statsSlice.reducer,
        connections: connectionsSlice.reducer,
        packets: packetsSlice.reducer,
        logs: logsSlice.reducer,
        strategies: strategiesSlice.reducer,
        settings: settingsSlice.reducer
    },
    middleware: (getDefaultMiddleware) => getDefaultMiddleware({
        serializableCheck: false
    })
});

export type RootState = ReturnType<typeof store.getState>;
export type AppDispatch = typeof store.dispatch;

// Экспорт actions
export const engineActions = engineSlice.actions;
export const providerActions = providerSlice.actions;
export const statsActions = statsSlice.actions;
export const connectionsActions = connectionsSlice.actions;
export const packetsActions = packetsSlice.actions;
export const logsActions = logsSlice.actions;
export const strategiesActions = strategiesSlice.actions;
export const settingsActions = settingsSlice.actions;