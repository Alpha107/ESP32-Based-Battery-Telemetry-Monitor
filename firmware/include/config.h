#pragma once

// Pin assignments — see docs/CONNECTIONS.md and shared/componentSpecs.json
// for the full wiring table these must match.
#define PIN_I2C_SDA 21
#define PIN_I2C_SCL 22
#define PIN_BOOT_BUTTON 0 // long-press clears saved WiFi credentials
#define PIN_STATUS_LED 2

// I2C addresses
#define INA219_I2C_ADDR 0x40
#define OLED_I2C_ADDR 0x3C
#define OLED_WIDTH 128
#define OLED_HEIGHT 64

// WiFi
#define WIFI_AP_NAME "BatteryMonitor-Setup"
#define WIFI_PORTAL_TIMEOUT_S 180
#define MDNS_HOSTNAME "batterymonitor"
#define BOOT_BUTTON_RESET_HOLD_MS 3000

// Battery defaults (overridable via POST /api/config, persisted in NVS —
// see shared/batteryProfiles.json for the full set of built-in profiles)
#define DEFAULT_CAPACITY_MAH 3000.0f
#define DEFAULT_CELL_COUNT 1

// Telemetry / logging cadence
#define TELEMETRY_INTERVAL_MS 1000
#define SENSOR_POLL_INTERVAL_MS 250
#define LOG_INTERVAL_MS 30000
// Capped well under the LittleFS partition size (see partitions.csv) — the
// dashboard build lives in the same partition and needs ~1.7MB of it.
#define LOG_MAX_BYTES (200 * 1024)

// Battery model thresholds — see firmware/src/battery_model.cpp
#define REST_CURRENT_THRESHOLD_MA 20.0f
#define REST_ANCHOR_DURATION_MS (5 * 60 * 1000UL)
// Full-charge-anchor voltage threshold, as a fraction of the active
// chemistry's rated full-charge voltage (was a flat 4.15V/4.20V ratio for
// Li-ion only — now applies proportionally to whichever profile is active,
// e.g. NiMH's 1.40V/cell or Alkaline's 1.60V/cell "fresh cell" voltage).
#define FULL_CHARGE_VOLTAGE_RATIO 0.988f
#define FULL_CHARGE_CURRENT_THRESHOLD_MA 50.0f
#define FULL_CHARGE_ANCHOR_DURATION_MS (2 * 60 * 1000UL)

#define FIRMWARE_VERSION "1.0.0"
