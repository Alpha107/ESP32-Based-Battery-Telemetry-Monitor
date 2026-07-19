export type BatteryStatus = "charging" | "discharging" | "idle" | "full";

/** Matches the firmware's WebSocket push / GET /api/status shape exactly — see docs/CONNECTIONS.md. */
export interface TelemetrySample {
  type: "telemetry";
  ts: number; // ms since epoch (device uses millis() since boot as a stand-in when no NTP sync)
  voltage: number; // V
  current_mA: number; // signed: positive = discharging, negative = charging
  power_mW: number;
  percent: number; // 0-100
  status: BatteryStatus;
  capacity_mAh: number;
  remaining_mAh: number;
  uptime_s: number;
  rssi: number; // dBm
}

export interface DeviceInfo {
  firmware_version: string;
  chip_model: string;
  mac: string;
  capacity_mAh: number;
  build_date: string;
  /** Battery profile id from shared/batteryProfiles.json, e.g. "liion_18650" or "nimh_aa". */
  battery_profile: string;
  cell_count: number;
}

export type HistoryRange = "1h" | "6h" | "24h" | "all";

export interface HistoryPoint {
  ts: number;
  voltage: number;
  current_mA: number;
  percent: number;
}

export type ConnectionState =
  | "mock"
  | "connecting"
  | "connected"
  | "disconnected"
  | "error"
  | "paused";

export type SourceMode = "live" | "mock";
