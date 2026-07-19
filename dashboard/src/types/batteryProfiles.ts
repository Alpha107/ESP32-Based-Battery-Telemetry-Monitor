export type Chemistry = "liion" | "nimh" | "alkaline" | "lithium_primary";

export interface BatteryProfile {
  id: string;
  name: string;
  chemistry: Chemistry;
  formFactor: string;
  rechargeable: boolean;
  /** Whether this project's on-board TP4056 stage applies — false means "charge externally" or "never charge". */
  onboardCharging: boolean;
  cellCountOptions: number[];
  defaultCellCount: number;
  capacityDefaultMah: number;
  capacityRangeMah: [number, number];
  fullVoltagePerCell: number;
  emptyVoltagePerCell: number;
  /** [percent, volts][], per cell, highest percent first. */
  ocvTablePerCell: [number, number][];
  notes: string;
}

export interface HardwareConstraints {
  minCellCountForBoost: number;
  minCellCountNote: string;
  dividerRatioNote: string;
}

export interface BatteryProfilesFile {
  profiles: BatteryProfile[];
  hardwareConstraints: HardwareConstraints;
}

/** A fully resolved selection: which profile, how many cells, what capacity — everything the simulator/firmware need. */
export interface BatterySelection {
  profileId: string;
  cellCount: number;
  capacityMah: number;
}
