// Типы сообщений IPC
export enum IPCMessageType {
  // Команды
  CMD_START = 0x0001,
  CMD_STOP = 0x0002,
  CMD_SET_STRATEGY = 0x0003,
  CMD_GET_STATS = 0x0004,
  CMD_SET_PARAM = 0x0005,
  CMD_PING = 0x0006,
  CMD_SHUTDOWN = 0x0007,

  // События
  EVENT_STARTED = 0x1001,
  EVENT_STOPPED = 0x1002,
  EVENT_ERROR = 0x1003,
  EVENT_STATS = 0x1004,
  EVENT_LOG = 0x1005,
  EVENT_PACKET = 0x1006,
  EVENT_STRATEGY_CHANGED = 0x1007,

  // Ответы
  RESPONSE_SUCCESS = 0x2001,
  RESPONSE_ERROR = 0x2002,
  RESPONSE_STATS = 0x2003,
  RESPONSE_PONG = 0x2004
}

// Стратегии обхода
export enum StrategyType {
  ALT1_SPLIT = 0,
  ALT2_TTL = 1,
  ALT3_FAKE = 2,
  ALT4_AGGRESSIVE = 3,
  ALT5_TLS = 4,
  CUSTOM = 5
}

// Статистика движка
export interface EngineStats {
  totalPackets: number;
  modifiedPackets: number;
  droppedPackets: number;
  bytesProcessed: number;
  packetsPerSecond: number;
  bytesPerSecond: number;
  uptimeMs: number;
  activeStrategy: StrategyType;
  cpuUsage: number;
  memoryUsage: number;
  activeConnections: number;
}

// Состояние соединения
export interface ConnectionInfo {
  id: string;
  srcIp: string;
  dstIp: string;
  srcPort: number;
  dstPort: number;
  protocol: 'TCP' | 'UDP';
  state: 'NEW' | 'ESTABLISHED' | 'CLOSING' | 'CLOSED';
  bytesSent: number;
  bytesReceived: number;
  packetsSent: number;
  packetsReceived: number;
  startTime: number;
  lastActivity: number;
  strategy: StrategyType;
}

// Пакет для мониторинга
export interface PacketInfo {
  timestamp: number;
  srcIp: string;
  dstIp: string;
  srcPort: number;
  dstPort: number;
  protocol: string;
  length: number;
  flags: string[];
  modified: boolean;
  strategy?: StrategyType;
}

// Настройки стратегии
export interface StrategyConfig {
  type: StrategyType;
  name: string;
  description: string;
  parameters: Record<string, string>;
  compatibleProviders: string[];
  isActive: boolean;
}

// Провайдер
export interface ProviderInfo {
  ip: string;
  name: string;
  asn: string;
  country: string;
  city: string;
  region: string;
}

// Лог сообщение
export interface LogMessage {
  timestamp: number;
  level: 'debug' | 'info' | 'warn' | 'error';
  message: string;
  source: 'engine' | 'ui' | 'system';
}

// Состояние приложения
export interface AppState {
  engineRunning: boolean;
  activeStrategy: StrategyType | null;
  provider: ProviderInfo | null;
  stats: EngineStats | null;
  connections: ConnectionInfo[];
  packets: PacketInfo[];
  logs: LogMessage[];
  strategies: StrategyConfig[];
  settings: AppSettings;
}

// Настройки приложения
export interface AppSettings {
  autoStart: boolean;
  minimizeToTray: boolean;
  darkMode: boolean;
  language: 'ru' | 'en';
  logLevel: 'debug' | 'info' | 'warn' | 'error';
  statsInterval: number;
  packetBufferSize: number;
  connectionBufferSize: number;
}