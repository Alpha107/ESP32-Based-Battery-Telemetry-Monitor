import type { DataSource } from "./dataSource";
import {
  getBatteryProfile,
  getBatteryProfiles,
  packPercentToVoltage,
} from "./batteryProfiles";
import type { BatteryProfile, BatterySelection } from "../types/batteryProfiles";
import type {
  BatteryStatus,
  ConnectionState,
  DeviceInfo,
  HistoryPoint,
  HistoryRange,
  TelemetrySample,
} from "../types/telemetry";

const RANGE_MS: Record<HistoryRange, number> = {
  "1h": 60 * 60 * 1000,
  "6h": 6 * 60 * 60 * 1000,
  "24h": 24 * 60 * 60 * 1000,
  all: Number.POSITIVE_INFINITY,
};

const DEFAULT_PROFILE = getBatteryProfiles()[0]; // liion_18650

/**
 * Simulates a plausible discharge (and, for on-board-charging profiles,
 * charge) cycle client-side so the entire dashboard and 3D viewer are
 * explorable with zero hardware attached. This is the default DataSource on
 * first load. Battery chemistry/cell-count/capacity are all switchable at
 * runtime via updateConfig — see shared/batteryProfiles.json.
 */
export class MockDataSource implements DataSource {
  readonly mode = "mock" as const;

  private profile: BatteryProfile;
  private cellCount: number;
  private capacityMah: number;
  private percent = 80;
  private phase: "discharging" | "charging" | "idle" = "discharging";
  private idleTicks = 0;
  private history: HistoryPoint[] = [];
  private timer: ReturnType<typeof setInterval> | null = null;
  private startedAt = Date.now();
  private onSampleCb: ((sample: TelemetrySample) => void) | null = null;

  constructor(selection?: BatterySelection) {
    this.profile = (selection && getBatteryProfile(selection.profileId)) || DEFAULT_PROFILE;
    this.cellCount = selection?.cellCount ?? this.profile.defaultCellCount;
    this.capacityMah = selection?.capacityMah ?? this.profile.capacityDefaultMah;
  }

  connect(
    onSample: (sample: TelemetrySample) => void,
    onState: (state: ConnectionState) => void,
  ): void {
    this.onSampleCb = onSample;
    onState("mock");
    this.emit(onSample);
    this.timer = setInterval(() => this.emit(onSample), 1000);
  }

  disconnect(): void {
    if (this.timer) clearInterval(this.timer);
    this.timer = null;
    this.onSampleCb = null;
  }

  pause(): void {
    if (this.timer) clearInterval(this.timer);
    this.timer = null;
  }

  resume(): void {
    if (this.timer || !this.onSampleCb) return;
    const onSample = this.onSampleCb;
    this.timer = setInterval(() => this.emit(onSample), 1000);
  }

  private emit(onSample: (sample: TelemetrySample) => void): void {
    this.advance();

    const currentMa = this.currentForPhase();
    const irDrop = currentMa > 0 ? currentMa * 0.00005 * this.cellCount : 0;
    const noise = (Math.random() - 0.5) * 0.012 * this.cellCount;
    const voltage = packPercentToVoltage(this.profile, this.cellCount, this.percent) - irDrop + noise;
    const status = this.statusFor(currentMa);

    const sample: TelemetrySample = {
      type: "telemetry",
      ts: Date.now(),
      voltage: round(voltage, 3),
      current_mA: round(currentMa, 1),
      power_mW: round(voltage * currentMa, 1),
      percent: round(this.percent, 1),
      status,
      capacity_mAh: this.capacityMah,
      remaining_mAh: Math.round((this.capacityMah * this.percent) / 100),
      uptime_s: Math.floor((Date.now() - this.startedAt) / 1000),
      rssi: -52 + Math.round((Math.random() - 0.5) * 8),
    };

    this.history.push({
      ts: sample.ts,
      voltage: sample.voltage,
      current_mA: sample.current_mA,
      percent: sample.percent,
    });
    if (this.history.length > 24 * 60 * 60) this.history.shift();

    onSample(sample);
  }

  private advance(): void {
    if (this.profile.onboardCharging) {
      // Li-ion-style: discharges, then simulates a full USB charge cycle.
      if (this.phase === "discharging") {
        this.percent -= 0.04 + Math.random() * 0.03;
        if (this.percent <= 12) this.phase = "charging";
      } else if (this.phase === "charging") {
        this.percent += 0.15 + Math.random() * 0.05;
        if (this.percent >= 100) {
          this.percent = 100;
          this.phase = "idle";
          this.idleTicks = 0;
        }
      } else {
        this.idleTicks += 1;
        if (this.idleTicks > 20) this.phase = "discharging";
      }
    } else {
      // No on-board charging (NiMH external-charge-only, or non-rechargeable
      // alkaline/lithium-primary): discharge only. At depletion, simulate a
      // cell swap (or an external NiMH recharge) so the demo keeps running —
      // never simulate "charging" current, since this build has no charger.
      if (this.phase === "discharging") {
        this.percent -= 0.05 + Math.random() * 0.03;
        if (this.percent <= 2) {
          this.phase = "idle";
          this.idleTicks = 0;
        }
      } else {
        this.idleTicks += 1;
        if (this.idleTicks > 4) {
          this.percent = 100;
          this.phase = "discharging";
        }
      }
    }
    this.percent = Math.min(100, Math.max(0, this.percent));
  }

  private currentForPhase(): number {
    if (this.phase === "discharging") return 140 + Math.random() * 80;
    if (this.phase === "charging") return -(400 + Math.random() * 200);
    return (Math.random() - 0.5) * 10;
  }

  private statusFor(currentMa: number): BatteryStatus {
    if (currentMa > 20) return "discharging";
    if (currentMa < -20) return "charging";
    if (this.percent >= 99.5) return "full";
    return "idle";
  }

  async getHistory(range: HistoryRange): Promise<HistoryPoint[]> {
    const windowMs = RANGE_MS[range];
    const cutoff = Date.now() - windowMs;
    return this.history.filter((h) => h.ts >= cutoff);
  }

  async getInfo(): Promise<DeviceInfo> {
    return {
      firmware_version: "mock-1.0.0",
      chip_model: "Simulated ESP32-WROOM-32",
      mac: "AA:BB:CC:DD:EE:FF",
      capacity_mAh: this.capacityMah,
      build_date: "demo mode",
      battery_profile: this.profile.id,
      cell_count: this.cellCount,
    };
  }

  async calibrate(): Promise<void> {
    // No-op in mock mode — the simulated curve has no drift to correct.
    // Real firmware uses this to snap the coulomb counter to the OCV table.
  }

  async updateConfig(
    config: Partial<{ capacity_mAh: number; battery_profile: string; cell_count: number }>,
  ): Promise<void> {
    if (config.battery_profile) {
      const next = getBatteryProfile(config.battery_profile);
      if (next) {
        this.profile = next;
        this.cellCount = next.defaultCellCount;
        this.capacityMah = next.capacityDefaultMah;
        this.percent = 85;
        this.phase = "discharging";
        // Prior history was simulated under a different chemistry/voltage
        // range — showing it alongside new samples would be misleading.
        this.history = [];
      }
    }
    if (config.cell_count && this.profile.cellCountOptions.includes(config.cell_count)) {
      this.cellCount = config.cell_count;
      this.history = [];
    }
    if (config.capacity_mAh) this.capacityMah = config.capacity_mAh;
  }
}

function round(n: number, digits: number): number {
  const f = 10 ** digits;
  return Math.round(n * f) / f;
}
