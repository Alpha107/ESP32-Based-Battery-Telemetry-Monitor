import type {
  ConnectionState,
  DeviceInfo,
  HistoryPoint,
  HistoryRange,
  SourceMode,
  TelemetrySample,
} from "../types/telemetry";

/**
 * A DataSource is anything that can feed the dashboard telemetry samples.
 * LiveDataSource talks to a real ESP32; MockDataSource simulates one. The
 * rest of the app (gauges, charts, 3D viewer) never knows which it has.
 */
export interface DataSource {
  readonly mode: SourceMode;
  connect(
    onSample: (sample: TelemetrySample) => void,
    onState: (state: ConnectionState) => void,
  ): void;
  disconnect(): void;
  /** Stops feeding samples without discarding the connection/host — resume() picks back up. */
  pause(): void;
  resume(): void;
  getHistory(range: HistoryRange): Promise<HistoryPoint[]>;
  getInfo(): Promise<DeviceInfo>;
  calibrate(): Promise<void>;
  updateConfig(
    config: Partial<{ capacity_mAh: number; battery_profile: string; cell_count: number }>,
  ): Promise<void>;
}
