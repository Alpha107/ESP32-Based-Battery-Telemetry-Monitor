# Firmware Guide

The firmware lives in `firmware/` and is a [PlatformIO](https://platformio.org/)
project (Arduino framework, ESP32). See `firmware/platformio.ini` for the
full dependency list and [CONNECTIONS.md](CONNECTIONS.md) for the pin
assignments it expects.

## Install PlatformIO

```bash
pip install platformio
```

PlatformIO Core (CLI) is all you need — no Arduino IDE, no VSCode extension
required, though the extension works fine too if you prefer a GUI.

## Build and flash

```bash
cd firmware
pio run                    # compile only, verifies everything builds
pio run -t upload          # compile + flash over USB
pio device monitor         # serial monitor at 115200 baud — shows boot logs, IP address
```

The firmware serves the dashboard from its own flash (LittleFS), so the
device is self-contained after flashing — no separate web server needed.
Before flashing the filesystem image, build the dashboard and copy it in:

```bash
cd dashboard
npm install
npm run build
rm -rf ../firmware/data/dashboard
mkdir -p ../firmware/data/dashboard
cp -r dist/* ../firmware/data/dashboard/

cd ../firmware
pio run -t uploadfs        # flashes the LittleFS image (dashboard + future logs)
```

Re-run the `dashboard` build + `uploadfs` steps any time you change the web
app; re-run `pio run -t upload` any time you change firmware source.

## First-boot WiFi setup

On first boot (or after a credentials reset), the ESP32 opens a WiFi access
point named **`BatteryMonitor-Setup`**. Connect to it from a phone or laptop,
and a captive portal should open automatically (or browse to `192.168.4.1`)
to enter your home WiFi credentials. The device then reboots and connects as
a normal WiFi client, reachable at `http://batterymonitor.local` or its DHCP
IP (shown in `pio device monitor`).

**To reset saved WiFi credentials:** hold the ESP32's BOOT button (`GPIO0`)
for 3+ seconds while powered on. This is a physical action on the device —
there's no remote/API way to trigger it, by design (it would otherwise be a
way to lock yourself out remotely).

## Configuration

Most tunables live in `firmware/include/config.h`: pin assignments, I2C
addresses, WiFi AP name/timeout, telemetry/logging intervals, and the
battery-model thresholds (rest/full-charge anchor durations, current
thresholds). Battery capacity (`capacity_mAh`) is runtime-configurable via
the dashboard's Settings page (`POST /api/config`) and persisted to NVS —
no reflash needed to change it.

## Native unit tests

The core battery-percentage algorithm (`firmware/src/battery_model.cpp`) is
hardware-independent and unit-tested separately from the ESP32 build:

```bash
cd firmware
pio test -e native
```

This requires a host C++ compiler (gcc/g++ or clang) — PlatformIO's ESP32
build doesn't need one (it downloads its own toolchain), but the native test
environment does. On Windows without one already installed, `scoop install
gcc` (or any MinGW-w64 distribution) is enough.

## Troubleshooting

- **Random resets when WiFi is active**: almost always the boost converter
  browning out under a WiFi TX current spike. Add a 470–1000µF bulk
  electrolytic capacitor across the boost converter's output — see
  [CONNECTIONS.md](CONNECTIONS.md#mt3608-boost-converter).
- **INA219 not detected** (logged as a warning on boot): check the I2C
  wiring and that `VIN+`/`VIN-` are oriented correctly per
  [WIRING.md](WIRING.md). The firmware still boots and serves the dashboard
  without it, just with no real telemetry.
- **LittleFS mount failed / dashboard doesn't load**: you likely haven't run
  `pio run -t uploadfs` yet, or the dashboard build wasn't copied into
  `firmware/data/dashboard/` first.
- **Flash too full**: the dashboard build (~1.7MB) and firmware image share
  a 4MB flash chip via a custom partition table
  (`firmware/partitions.csv`) — a single ~1.4MB app partition and a ~2.5MB
  LittleFS partition, sized specifically to fit both. If you add
  dependencies and it stops fitting, that partition table is the first
  place to adjust.
