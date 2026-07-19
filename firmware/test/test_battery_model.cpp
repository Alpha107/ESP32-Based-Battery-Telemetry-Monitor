// Hardware-independent tests for the OCV-table + coulomb-counting battery
// model, including multi-chemistry/cell-count support. Run with
// `pio test -e native` — no ESP32 board required.
#include <unity.h>
#include "../src/battery_model.h"
#include "config.h"

const BatteryProfile LIION_1S = {BatteryChemistry::LiIon, 1};
const BatteryProfile NIMH_4S = {BatteryChemistry::NiMH, 4};
const BatteryProfile ALKALINE_4S = {BatteryChemistry::Alkaline, 4};

void setUp(void) {}
void tearDown(void) {}

static void test_ocv_endpoints(void) {
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 100.0f, ocvVoltageToPercent(BatteryChemistry::LiIon, 1, 4.20f));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 100.0f, ocvVoltageToPercent(BatteryChemistry::LiIon, 1, 5.0f)); // clamps above table
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, ocvVoltageToPercent(BatteryChemistry::LiIon, 1, 3.00f));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, ocvVoltageToPercent(BatteryChemistry::LiIon, 1, 2.5f)); // clamps below table
}

static void test_ocv_midpoint_interpolation(void) {
  // Halfway between the 60% (3.87V) and 50% (3.82V) table rows.
  float pct = ocvVoltageToPercent(BatteryChemistry::LiIon, 1, 3.845f);
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 55.0f, pct);
}

static void test_ocv_roundtrip(void) {
  for (float p = 0; p <= 100; p += 10) {
    float v = ocvPercentToVoltage(BatteryChemistry::LiIon, 1, p);
    float roundTripped = ocvVoltageToPercent(BatteryChemistry::LiIon, 1, v);
    TEST_ASSERT_FLOAT_WITHIN(0.5f, p, roundTripped);
  }
}

static void test_ocv_scales_with_cell_count(void) {
  // A 4-cell pack at 100% should read ~4x a single cell's 100% voltage.
  float oneCell = ocvPercentToVoltage(BatteryChemistry::NiMH, 1, 100.0f);
  float fourCell = ocvPercentToVoltage(BatteryChemistry::NiMH, 4, 100.0f);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, oneCell * 4.0f, fourCell);
}

static void test_ocv_differs_by_chemistry(void) {
  // Same percent, different chemistries, should not coincide — each has its
  // own curve (Li-ion ~4.2V/cell vs NiMH ~1.4V/cell at 100%).
  float liion = ocvPercentToVoltage(BatteryChemistry::LiIon, 1, 100.0f);
  float nimh = ocvPercentToVoltage(BatteryChemistry::NiMH, 1, 100.0f);
  TEST_ASSERT_TRUE(liion > nimh + 1.0f);
}

static void test_chemistry_string_roundtrip(void) {
  const BatteryChemistry all[] = {BatteryChemistry::LiIon, BatteryChemistry::NiMH,
                                   BatteryChemistry::Alkaline, BatteryChemistry::LithiumPrimary};
  for (BatteryChemistry c : all) {
    BatteryChemistry parsed;
    TEST_ASSERT_TRUE(chemistryFromString(chemistryToString(c), parsed));
    TEST_ASSERT_EQUAL_INT((int)c, (int)parsed);
  }
  BatteryChemistry unused;
  TEST_ASSERT_FALSE(chemistryFromString("not-a-real-chemistry", unused));
}

static void test_init_seeds_from_voltage(void) {
  BatteryState state;
  batteryModelInit(state, LIION_1S, 3000.0f, 4.20f); // full
  TEST_ASSERT_FLOAT_WITHIN(1.0f, 3000.0f, state.remainingMah);
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 100.0f, batteryModelPercent(state));
}

static void test_init_seeds_multi_cell_nimh(void) {
  BatteryState state;
  // 4x NiMH at 100% = ~5.6V pack (1.40V/cell x 4).
  batteryModelInit(state, NIMH_4S, 2000.0f, 5.6f);
  TEST_ASSERT_FLOAT_WITHIN(2.0f, 2000.0f, state.remainingMah);
}

static void test_coulomb_counting_discharge(void) {
  BatteryState state;
  batteryModelInit(state, LIION_1S, 3000.0f, 3.82f); // ~50%, avoids full-charge anchor path
  unsigned long t0 = 0;
  batteryModelUpdate(state, {3.82f, 300.0f}, t0); // first sample just seeds lastUpdateMs

  // One hour later at a steady 300mA discharge should remove ~300mAh.
  unsigned long t1 = t0 + 3600UL * 1000UL;
  batteryModelUpdate(state, {3.7f, 300.0f}, t1);

  TEST_ASSERT_FLOAT_WITHIN(5.0f, 1200.0f, state.remainingMah); // 1500 - 300
}

static void test_coulomb_counting_charge_increases_remaining(void) {
  BatteryState state;
  batteryModelInit(state, LIION_1S, 3000.0f, 3.70f); // ~mid-charge, well under full-charge voltage
  unsigned long t0 = 0;
  batteryModelUpdate(state, {3.70f, -500.0f}, t0);

  unsigned long t1 = t0 + 1800UL * 1000UL; // 30 minutes charging at 500mA
  batteryModelUpdate(state, {3.75f, -500.0f}, t1);

  float before = state.capacityMah * ocvVoltageToPercent(BatteryChemistry::LiIon, 1, 3.70f) / 100.0f;
  TEST_ASSERT_TRUE(state.remainingMah > before);
}

static void test_remaining_clamps_to_capacity(void) {
  BatteryState state;
  batteryModelInit(state, LIION_1S, 3000.0f, 4.20f); // already full
  unsigned long t0 = 0;
  batteryModelUpdate(state, {4.20f, -1000.0f}, t0);
  unsigned long t1 = t0 + 3600UL * 1000UL;
  batteryModelUpdate(state, {4.20f, -1000.0f}, t1); // charging past 100% should clamp
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 3000.0f, state.remainingMah);
}

static void test_remaining_clamps_to_zero(void) {
  BatteryState state;
  batteryModelInit(state, LIION_1S, 3000.0f, 3.00f); // already empty
  unsigned long t0 = 0;
  batteryModelUpdate(state, {3.00f, 1000.0f}, t0);
  unsigned long t1 = t0 + 3600UL * 1000UL;
  batteryModelUpdate(state, {3.00f, 1000.0f}, t1); // discharging past 0% should clamp
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, state.remainingMah);
}

static void test_full_charge_anchor_snaps_to_capacity(void) {
  BatteryState state;
  // Deliberately mis-seed the coulomb counter low so the anchor's effect is visible.
  batteryModelInit(state, LIION_1S, 3000.0f, 3.90f);
  state.remainingMah = 2000.0f;

  unsigned long t = 0;
  batteryModelUpdate(state, {4.18f, 10.0f}, t); // above full-charge voltage, tapering current

  // Advance past the full-charge anchor duration while conditions hold.
  t += FULL_CHARGE_ANCHOR_DURATION_MS + 1000UL;
  batteryModelUpdate(state, {4.18f, 10.0f}, t);

  TEST_ASSERT_FLOAT_WITHIN(0.01f, 3000.0f, state.remainingMah);
}

static void test_full_charge_anchor_scales_for_alkaline_pack(void) {
  // 4x alkaline at 100% = 6.4V; the anchor threshold should scale to this
  // pack's voltage, not stay pinned near Li-ion's ~4.1V.
  BatteryState state;
  batteryModelInit(state, ALKALINE_4S, 2200.0f, 6.0f);
  state.remainingMah = 1000.0f;

  // 4 x 1.60V/cell (100%) x FULL_CHARGE_VOLTAGE_RATIO (0.988) = ~6.32V threshold.
  unsigned long t = 0;
  batteryModelUpdate(state, {6.38f, 5.0f}, t); // near-fresh voltage, near-idle current
  t += FULL_CHARGE_ANCHOR_DURATION_MS + 1000UL;
  batteryModelUpdate(state, {6.38f, 5.0f}, t);

  TEST_ASSERT_FLOAT_WITHIN(0.01f, 2200.0f, state.remainingMah);
}

static void test_rest_anchor_pulls_toward_ocv(void) {
  BatteryState state;
  batteryModelInit(state, LIION_1S, 3000.0f, 3.82f); // seeds remainingMah at the 50% OCV point
  state.remainingMah = 2700.0f;                       // then desync it from the OCV estimate (90%)

  unsigned long t = 0;
  batteryModelUpdate(state, {3.82f, 0.0f}, t); // at rest (0mA)

  t += REST_ANCHOR_DURATION_MS + 1000UL;
  float before = state.remainingMah;
  batteryModelUpdate(state, {3.82f, 0.0f}, t);

  float ocvTarget = state.capacityMah * ocvVoltageToPercent(BatteryChemistry::LiIon, 1, 3.82f) / 100.0f;
  TEST_ASSERT_TRUE(state.remainingMah < before);   // moved down toward the ~50% OCV target
  TEST_ASSERT_TRUE(state.remainingMah > ocvTarget); // but only partway (gentle pull, not a snap)
}

static void test_status_classification(void) {
  BatteryState state;
  batteryModelInit(state, LIION_1S, 3000.0f, 3.82f);

  TEST_ASSERT_EQUAL_INT((int)BatteryStatus::Discharging,
                         (int)batteryModelStatus({3.8f, 150.0f}, state));
  TEST_ASSERT_EQUAL_INT((int)BatteryStatus::Charging,
                         (int)batteryModelStatus({3.9f, -150.0f}, state));
  TEST_ASSERT_EQUAL_INT((int)BatteryStatus::Idle,
                         (int)batteryModelStatus({3.82f, 5.0f}, state));
}

static void test_status_full_when_topped_up(void) {
  BatteryState state;
  batteryModelInit(state, LIION_1S, 3000.0f, 4.20f);
  TEST_ASSERT_EQUAL_INT((int)BatteryStatus::Full,
                         (int)batteryModelStatus({4.20f, 2.0f}, state));
}

static void test_calibrate_snaps_immediately(void) {
  BatteryState state;
  batteryModelInit(state, LIION_1S, 3000.0f, 3.82f);
  state.remainingMah = 500.0f; // way out of sync

  batteryModelCalibrate(state, 4.20f);
  TEST_ASSERT_FLOAT_WITHIN(1.0f, 3000.0f, state.remainingMah);
}

static void test_set_profile_switches_chemistry_and_resets_estimate(void) {
  BatteryState state;
  batteryModelInit(state, LIION_1S, 3000.0f, 3.82f); // ~50%

  batteryModelSetProfile(state, NIMH_4S, 2000.0f);

  TEST_ASSERT_EQUAL_INT((int)BatteryChemistry::NiMH, (int)state.profile.chemistry);
  TEST_ASSERT_EQUAL_INT(4, state.profile.cellCount);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 2000.0f, state.capacityMah);
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 85.0f, batteryModelPercent(state));
}

static void test_set_capacity_preserves_percent(void) {
  // Regression test: editing just the mAh number (e.g. correcting a typo)
  // must not silently shift the reported percent by leaving remainingMah's
  // raw value unchanged against a new capacity.
  BatteryState state;
  batteryModelInit(state, LIION_1S, 3000.0f, 3.82f); // ~50%
  float percentBefore = batteryModelPercent(state);

  batteryModelSetCapacity(state, 2000.0f);

  TEST_ASSERT_FLOAT_WITHIN(0.01f, 2000.0f, state.capacityMah);
  TEST_ASSERT_FLOAT_WITHIN(0.5f, percentBefore, batteryModelPercent(state));
}

int main(int argc, char **argv) {
  UNITY_BEGIN();
  RUN_TEST(test_ocv_endpoints);
  RUN_TEST(test_ocv_midpoint_interpolation);
  RUN_TEST(test_ocv_roundtrip);
  RUN_TEST(test_ocv_scales_with_cell_count);
  RUN_TEST(test_ocv_differs_by_chemistry);
  RUN_TEST(test_chemistry_string_roundtrip);
  RUN_TEST(test_init_seeds_from_voltage);
  RUN_TEST(test_init_seeds_multi_cell_nimh);
  RUN_TEST(test_coulomb_counting_discharge);
  RUN_TEST(test_coulomb_counting_charge_increases_remaining);
  RUN_TEST(test_remaining_clamps_to_capacity);
  RUN_TEST(test_remaining_clamps_to_zero);
  RUN_TEST(test_full_charge_anchor_snaps_to_capacity);
  RUN_TEST(test_full_charge_anchor_scales_for_alkaline_pack);
  RUN_TEST(test_rest_anchor_pulls_toward_ocv);
  RUN_TEST(test_status_classification);
  RUN_TEST(test_status_full_when_topped_up);
  RUN_TEST(test_calibrate_snaps_immediately);
  RUN_TEST(test_set_profile_switches_chemistry_and_resets_estimate);
  RUN_TEST(test_set_capacity_preserves_percent);
  return UNITY_END();
}
