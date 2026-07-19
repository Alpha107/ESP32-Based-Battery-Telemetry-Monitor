#pragma once

// Hardware-independent battery percentage model: OCV-table lookup blended
// with coulomb counting. No Arduino/ESP32 dependency so this can be unit
// tested on the host — see firmware/test/test_battery_model.cpp.
//
// Supports multiple battery chemistries/cell-counts at runtime (Li-ion,
// NiMH, Alkaline, Lithium Primary) — see shared/batteryProfiles.json, which
// is the source of truth these OCV tables are hand-transcribed from (keep
// in sync; the ESP32 can't read JSON at compile time). The dashboard's
// MockDataSource mirrors the same tables in TypeScript.

enum class BatteryChemistry { LiIon, NiMH, Alkaline, LithiumPrimary };
enum class BatteryStatus { Charging, Discharging, Idle, Full };

struct BatteryProfile {
  BatteryChemistry chemistry = BatteryChemistry::LiIon;
  int cellCount = 1; // cells wired in series

  BatteryProfile() = default;
  BatteryProfile(BatteryChemistry c, int n) : chemistry(c), cellCount(n) {}
};

struct BatteryReading {
  float voltage;    // V, pack-level (all cells in series)
  float current_mA; // signed: positive = discharging, negative = charging
};

struct BatteryState {
  BatteryProfile profile;
  float capacityMah;
  float remainingMah; // coulomb-counter estimate
  unsigned long lastUpdateMs = 0;
  unsigned long restSinceMs = 0; // valid only while restTimerActive
  bool restTimerActive = false;
  unsigned long fullSinceMs = 0; // valid only while fullTimerActive
  bool fullTimerActive = false;
  bool hasLastUpdate = false;
};

// OCV table lookup for the given chemistry, at pack level (voltage scaled by
// cellCount). Linear interpolation between the nearest table entries.
float ocvVoltageToPercent(BatteryChemistry chemistry, int cellCount, float voltage);
float ocvPercentToVoltage(BatteryChemistry chemistry, int cellCount, float percent);

// String <-> enum for the chemistry field in POST /api/config — keep the
// string values in sync with shared/batteryProfiles.json's `chemistry` field.
const char *chemistryToString(BatteryChemistry chemistry);
bool chemistryFromString(const char *s, BatteryChemistry &out);

// Seeds the model at boot: sets capacity/profile and an initial remaining_mAh
// from the OCV table using the first voltage reading (no history yet).
void batteryModelInit(BatteryState &state, BatteryProfile profile, float capacityMah,
                       float initialVoltage);

// Switches chemistry/cell-count/capacity at runtime (POST /api/config).
// Resets the estimate to a fixed 85% rather than trying to translate the old
// reading into a different chemistry's scale — mirrors the dashboard's
// MockDataSource, which does the same on a profile change.
void batteryModelSetProfile(BatteryState &state, BatteryProfile profile, float capacityMah);

// Changes just the rated capacity (chemistry/cell-count unchanged) — e.g. the
// user correcting the mAh number for the same physical cells. Rescales
// remainingMah to preserve the current PERCENT rather than leaving the raw
// mAh untouched, which would otherwise silently shift the reported percent.
void batteryModelSetCapacity(BatteryState &state, float capacityMah);

// Call on every sensor reading. Advances the coulomb counter by elapsed
// time * current, then applies rest/full-charge anchoring against the OCV
// table so long-run drift gets corrected without needing a lab reference.
void batteryModelUpdate(BatteryState &state, const BatteryReading &reading, unsigned long nowMs);

// Forces an immediate snap to the OCV-table estimate for the given voltage
// (used by POST /api/calibrate).
void batteryModelCalibrate(BatteryState &state, float voltage);

float batteryModelPercent(const BatteryState &state);
BatteryStatus batteryModelStatus(const BatteryReading &reading, const BatteryState &state);
