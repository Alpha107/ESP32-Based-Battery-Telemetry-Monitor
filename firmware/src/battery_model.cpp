#include "battery_model.h"
#include "config.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace {

struct OcvPoint {
  float percent;
  float voltsPerCell;
};

// Per-cell tables, highest percent first. Mirrors shared/batteryProfiles.json
// and dashboard/src/api/batteryProfiles.ts — keep all three in sync if you
// tune a curve. These are typical/approximate curves for each chemistry, not
// lab-measured for a specific brand; see docs/CONNECTIONS.md for caveats.
constexpr OcvPoint LIION_TABLE[] = {
    {100, 4.20f}, {90, 4.06f}, {80, 3.98f}, {70, 3.92f}, {60, 3.87f},
    {50, 3.82f},  {40, 3.79f}, {30, 3.77f}, {20, 3.73f}, {10, 3.65f},
    {5, 3.30f},   {0, 3.00f},
};
constexpr OcvPoint NIMH_TABLE[] = {
    {100, 1.40f}, {90, 1.32f}, {80, 1.28f}, {70, 1.25f}, {60, 1.23f},
    {50, 1.22f},  {40, 1.21f}, {30, 1.20f}, {20, 1.18f}, {10, 1.13f},
    {5, 1.05f},   {0, 0.90f},
};
constexpr OcvPoint ALKALINE_TABLE[] = {
    {100, 1.60f}, {90, 1.50f}, {80, 1.40f}, {70, 1.32f}, {60, 1.25f},
    {50, 1.20f},  {40, 1.15f}, {30, 1.10f}, {20, 1.05f}, {10, 0.98f},
    {5, 0.92f},   {0, 0.80f},
};
constexpr OcvPoint LITHIUM_PRIMARY_TABLE[] = {
    {100, 1.80f}, {90, 1.70f}, {80, 1.65f}, {70, 1.62f}, {60, 1.60f},
    {50, 1.58f},  {40, 1.55f}, {30, 1.52f}, {20, 1.45f}, {10, 1.30f},
    {5, 1.10f},   {0, 0.90f},
};

struct TableRef {
  const OcvPoint *points;
  int len;
};

TableRef tableFor(BatteryChemistry chemistry) {
  switch (chemistry) {
    case BatteryChemistry::NiMH:
      return {NIMH_TABLE, sizeof(NIMH_TABLE) / sizeof(OcvPoint)};
    case BatteryChemistry::Alkaline:
      return {ALKALINE_TABLE, sizeof(ALKALINE_TABLE) / sizeof(OcvPoint)};
    case BatteryChemistry::LithiumPrimary:
      return {LITHIUM_PRIMARY_TABLE, sizeof(LITHIUM_PRIMARY_TABLE) / sizeof(OcvPoint)};
    case BatteryChemistry::LiIon:
    default:
      return {LIION_TABLE, sizeof(LIION_TABLE) / sizeof(OcvPoint)};
  }
}

float lerp(float a, float b, float t) { return a + (b - a) * t; }

} // namespace

float ocvVoltageToPercent(BatteryChemistry chemistry, int cellCount, float voltage) {
  const TableRef t = tableFor(chemistry);
  const float perCell = voltage / static_cast<float>(cellCount);

  if (perCell >= t.points[0].voltsPerCell) return 100.0f;
  if (perCell <= t.points[t.len - 1].voltsPerCell) return 0.0f;
  for (int i = 0; i < t.len - 1; i++) {
    const OcvPoint &hi = t.points[i];
    const OcvPoint &lo = t.points[i + 1];
    if (perCell <= hi.voltsPerCell && perCell >= lo.voltsPerCell) {
      float frac = (perCell - lo.voltsPerCell) / (hi.voltsPerCell - lo.voltsPerCell);
      return lerp(lo.percent, hi.percent, frac);
    }
  }
  return 0.0f;
}

float ocvPercentToVoltage(BatteryChemistry chemistry, int cellCount, float percent) {
  const TableRef t = tableFor(chemistry);
  float perCell;

  if (percent >= t.points[0].percent) {
    perCell = t.points[0].voltsPerCell;
  } else if (percent <= t.points[t.len - 1].percent) {
    perCell = t.points[t.len - 1].voltsPerCell;
  } else {
    perCell = t.points[t.len - 1].voltsPerCell;
    for (int i = 0; i < t.len - 1; i++) {
      const OcvPoint &hi = t.points[i];
      const OcvPoint &lo = t.points[i + 1];
      if (percent <= hi.percent && percent >= lo.percent) {
        float frac = (percent - lo.percent) / (hi.percent - lo.percent);
        perCell = lerp(lo.voltsPerCell, hi.voltsPerCell, frac);
        break;
      }
    }
  }
  return perCell * static_cast<float>(cellCount);
}

const char *chemistryToString(BatteryChemistry chemistry) {
  switch (chemistry) {
    case BatteryChemistry::NiMH: return "nimh";
    case BatteryChemistry::Alkaline: return "alkaline";
    case BatteryChemistry::LithiumPrimary: return "lithium_primary";
    case BatteryChemistry::LiIon:
    default: return "liion";
  }
}

bool chemistryFromString(const char *s, BatteryChemistry &out) {
  if (!s) return false;
  if (std::strcmp(s, "liion") == 0) { out = BatteryChemistry::LiIon; return true; }
  if (std::strcmp(s, "nimh") == 0) { out = BatteryChemistry::NiMH; return true; }
  if (std::strcmp(s, "alkaline") == 0) { out = BatteryChemistry::Alkaline; return true; }
  if (std::strcmp(s, "lithium_primary") == 0) { out = BatteryChemistry::LithiumPrimary; return true; }
  return false;
}

void batteryModelInit(BatteryState &state, BatteryProfile profile, float capacityMah,
                       float initialVoltage) {
  state.profile = profile;
  state.capacityMah = capacityMah;
  float pct = ocvVoltageToPercent(profile.chemistry, profile.cellCount, initialVoltage);
  state.remainingMah = capacityMah * pct / 100.0f;
  state.lastUpdateMs = 0;
  state.restSinceMs = 0;
  state.restTimerActive = false;
  state.fullSinceMs = 0;
  state.fullTimerActive = false;
  state.hasLastUpdate = false;
}

void batteryModelSetProfile(BatteryState &state, BatteryProfile profile, float capacityMah) {
  state.profile = profile;
  state.capacityMah = capacityMah;
  // A different chemistry's mAh number isn't meaningful carried over from
  // the old one — reset to a fixed 85%, matching the dashboard's
  // MockDataSource on a profile switch, rather than a discontinuous jump.
  state.remainingMah = capacityMah * 0.85f;
  state.restTimerActive = false;
  state.fullTimerActive = false;
}

void batteryModelSetCapacity(BatteryState &state, float capacityMah) {
  float pct = batteryModelPercent(state);
  state.capacityMah = capacityMah;
  state.remainingMah = capacityMah * pct / 100.0f;
}

void batteryModelUpdate(BatteryState &state, const BatteryReading &reading, unsigned long nowMs) {
  if (state.hasLastUpdate) {
    unsigned long elapsedMs = nowMs - state.lastUpdateMs; // unsigned wraparound-safe
    float elapsedHours = elapsedMs / 3600000.0f;
    state.remainingMah -= reading.current_mA * elapsedHours;
    state.remainingMah = std::max(0.0f, std::min(state.capacityMah, state.remainingMah));
  }
  state.lastUpdateMs = nowMs;
  state.hasLastUpdate = true;

  // Rest anchor: once the pack has been near-idle long enough for voltage
  // to settle, gently pull the coulomb-counter estimate toward the OCV table.
  bool resting = std::fabs(reading.current_mA) < REST_CURRENT_THRESHOLD_MA;
  if (resting) {
    if (!state.restTimerActive) {
      state.restTimerActive = true;
      state.restSinceMs = nowMs;
    }
    if (nowMs - state.restSinceMs >= REST_ANCHOR_DURATION_MS) {
      float ocvMah = state.capacityMah *
                      ocvVoltageToPercent(state.profile.chemistry, state.profile.cellCount, reading.voltage) /
                      100.0f;
      state.remainingMah = lerp(state.remainingMah, ocvMah, 0.1f);
    }
  } else {
    state.restTimerActive = false;
  }

  // Full-charge anchor: the TP4056's CHRG/STDBY pins aren't wired in this
  // design (and non-Li-ion builds have no on-board charger at all), so
  // "topped up" is inferred from voltage + tapering current — scaled to
  // whichever chemistry/cell-count is active (see FULL_CHARGE_VOLTAGE_RATIO).
  float fullVoltage = ocvPercentToVoltage(state.profile.chemistry, state.profile.cellCount, 100.0f) *
                       FULL_CHARGE_VOLTAGE_RATIO;
  bool atFullConditions = reading.voltage > fullVoltage &&
                           std::fabs(reading.current_mA) < FULL_CHARGE_CURRENT_THRESHOLD_MA;
  if (atFullConditions) {
    if (!state.fullTimerActive) {
      state.fullTimerActive = true;
      state.fullSinceMs = nowMs;
    }
    if (nowMs - state.fullSinceMs >= FULL_CHARGE_ANCHOR_DURATION_MS) {
      state.remainingMah = state.capacityMah;
    }
  } else {
    state.fullTimerActive = false;
  }
}

void batteryModelCalibrate(BatteryState &state, float voltage) {
  state.remainingMah = state.capacityMah *
                        ocvVoltageToPercent(state.profile.chemistry, state.profile.cellCount, voltage) /
                        100.0f;
  state.restTimerActive = false;
  state.fullTimerActive = false;
}

float batteryModelPercent(const BatteryState &state) {
  if (state.capacityMah <= 0) return 0.0f;
  return 100.0f * state.remainingMah / state.capacityMah;
}

BatteryStatus batteryModelStatus(const BatteryReading &reading, const BatteryState &state) {
  if (reading.current_mA > REST_CURRENT_THRESHOLD_MA) return BatteryStatus::Discharging;
  if (reading.current_mA < -REST_CURRENT_THRESHOLD_MA) return BatteryStatus::Charging;
  if (batteryModelPercent(state) >= 99.5f) return BatteryStatus::Full;
  return BatteryStatus::Idle;
}
