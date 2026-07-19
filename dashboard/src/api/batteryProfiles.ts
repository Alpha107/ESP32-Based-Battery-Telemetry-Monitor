import profilesJson from "../../../shared/batteryProfiles.json";
import type {
  BatteryProfile,
  BatteryProfilesFile,
  BatterySelection,
  HardwareConstraints,
} from "../types/batteryProfiles";

const data = profilesJson as unknown as BatteryProfilesFile;

export function getBatteryProfiles(): BatteryProfile[] {
  return data.profiles;
}

export function getBatteryProfile(id: string): BatteryProfile | undefined {
  return data.profiles.find((p) => p.id === id);
}

export function getHardwareConstraints(): HardwareConstraints {
  return data.hardwareConstraints;
}

export function defaultSelection(profile: BatteryProfile): BatterySelection {
  return {
    profileId: profile.id,
    cellCount: profile.defaultCellCount,
    capacityMah: profile.capacityDefaultMah,
  };
}

/** Pack-level [percent, volts][] — the per-cell table scaled by cell count (cells in series sum their voltages). */
export function packOcvTable(profile: BatteryProfile, cellCount: number): [number, number][] {
  return profile.ocvTablePerCell.map(([percent, volts]) => [percent, volts * cellCount]);
}

function interpolate(table: [number, number][], x: number, xIndex: 0 | 1, yIndex: 0 | 1): number {
  const first = table[0];
  const last = table[table.length - 1];
  if (x >= first[xIndex]) return first[yIndex];
  if (x <= last[xIndex]) return last[yIndex];
  for (let i = 0; i < table.length - 1; i++) {
    const hi = table[i];
    const lo = table[i + 1];
    if (x <= hi[xIndex] && x >= lo[xIndex]) {
      const t = (x - lo[xIndex]) / (hi[xIndex] - lo[xIndex]);
      return lo[yIndex] + t * (hi[yIndex] - lo[yIndex]);
    }
  }
  return last[yIndex];
}

export function packVoltageToPercent(profile: BatteryProfile, cellCount: number, voltage: number): number {
  return interpolate(packOcvTable(profile, cellCount), voltage, 1, 0);
}

export function packPercentToVoltage(profile: BatteryProfile, cellCount: number, percent: number): number {
  return interpolate(packOcvTable(profile, cellCount), percent, 0, 1);
}

export function packFullVoltage(profile: BatteryProfile, cellCount: number): number {
  return profile.fullVoltagePerCell * cellCount;
}

export function packEmptyVoltage(profile: BatteryProfile, cellCount: number): number {
  return profile.emptyVoltagePerCell * cellCount;
}
