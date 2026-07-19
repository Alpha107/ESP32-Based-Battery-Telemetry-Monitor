# Connection Reference

Per-component specs and pinouts. This is the human-readable rendering of
[shared/componentSpecs.json](../shared/componentSpecs.json) — the same JSON
file backs the 3D viewer's click-to-inspect info panel
(`dashboard/src/three/InfoPanel.tsx`) and the dashboard's About page (which
has its own build-mode toggle), so clicking a part in the browser shows
exactly what's documented here.

For how these parts wire together, see [WIRING.md](WIRING.md). For the
physical build order, see [ASSEMBLY.md](ASSEMBLY.md).

## Two ways to build this

This project supports two sensing approaches — pick one based on what parts
you have:

| | Current sensing (recommended) | Voltage divider only |
|---|---|---|
| Sensor | INA219 (I2C) | 2× resistor |
| Extra cost | ~$2–3 | ~$0.10 |
| Wiring complexity | I2C (2 wires + power) | 1 ADC wire + ground |
| Percentage method | Hybrid OCV table + coulomb counting | OCV table only |
| Accuracy under load | Good — current is measured directly | Weaker — voltage sags under load, divider can't see current |
| mAh remaining tracking | Real | Not available |

Everything else — charging/protection (TP4056), the boost converter, the
ESP32, the optional OLED — is identical either way; only the sensing path
changes. Component sections below are tagged **(current build)**,
**(voltage build)**, or apply to both when untagged.

## ESP32-WROOM-32 DevKit

| | |
|---|---|
| MCU | Xtensa LX6 dual-core @ 240MHz |
| WiFi | 802.11 b/g/n, 2.4GHz |
| Flash | 4MB (see `firmware/partitions.csv` for how it's partitioned) |
| Logic | 3.3V, powered via `VIN`/`USB` at 5V |

| Pin | Function |
|-----|----------|
| `GPIO21` | I2C SDA → INA219 *(current build)*, OLED |
| `GPIO22` | I2C SCL → INA219 *(current build)*, OLED |
| `GPIO34` | ADC input, input-only pin → divider midpoint *(voltage build)* |
| `3V3` | 3.3V rail out → INA219 `VCC` *(current build)*, OLED `VCC` |
| `GND` | Common ground |
| `VIN` / `5V` | 5V power in, from the boost converter |
| `GPIO0` | BOOT button (on-board). Long-press (3s) at runtime clears saved WiFi credentials and reopens the setup captive portal — see [FIRMWARE.md](FIRMWARE.md). |
| `GPIO2` | On-board status LED: slow blink = AP/setup mode, solid = connected. |

## INA219 Current/Voltage Sensor *(current build)*

I2C bidirectional current + bus-voltage sensor, default address `0x40`
(solder-jumper selectable `0x40`–`0x4F` if you add a second I2C device that
collides). 0.1Ω shunt, ±3.2A range on most breakouts.

| Pin | Function |
|-----|----------|
| `VCC` | 3.3V from ESP32 |
| `GND` | Common ground |
| `SDA` | I2C data → ESP32 `GPIO21` |
| `SCL` | I2C clock → ESP32 `GPIO22` |
| `VIN+` | High side of shunt — from TP4056 `OUT+` (battery side) |
| `VIN-` | Low side of shunt — to boost converter `IN+` (load side) |

**Known limitation:** because the INA219 sits in series on the positive
rail, there's a small IR drop (~10–20mV at typical ESP32 currents through the
0.1Ω shunt) between true battery voltage and measured bus voltage —
negligible for hobby-accuracy percentage estimation.

## Voltage Divider *(voltage build)*

Two resistors, no sensor board — the cheapest way to read battery voltage.
Not present in the current-sensing build at all.

| Pin | Function |
|-----|----------|
| `TOP` (R1) | To the protected battery rail (TP4056 `OUT+`) |
| `TAP` (midpoint) | Divided voltage → ESP32 `GPIO34` |
| `BOTTOM` (R2) | To common ground |

Use equal-value resistors (100kΩ/100kΩ recommended) for a clean 2:1 divide —
a full 4.2V charge then reads as ~2.1V, safely inside the ESP32 ADC's ~3.3V
range. Higher resistor values reduce the divider's constant parasitic drain
on the battery (~21µA at 100kΩ/100kΩ, 4.2V) at the cost of a noisier ADC
reading. The ESP32's ADC is nonlinear near the rails and varies chip to
chip — expect to calibrate per board for good accuracy.

## 18650 Li-ion Cell

| | |
|---|---|
| Nominal voltage | 3.7V |
| Full charge | 4.20V |
| Protection cutoff | ~2.5–3.0V (protection-board dependent) |
| Typical capacity | 2600–3500mAh |
| Dimensions | 18mm diameter × 65mm length |

Never wire a bare cell directly to the load or charger — always through a
protection circuit (the TP4056 module below). See [SAFETY.md](SAFETY.md).

## TP4056 Charger + Protection Module

USB-C charger with DW01A (protection) + FS8205A (dual MOSFET) — over-charge,
over-discharge, over-current, and short-circuit protection on one board.
Identical in both builds — charging/protection is independent of how you
sense the battery.

| Pin | Function |
|-----|----------|
| `BAT+` / `BAT-` | To the cell |
| `OUT+` | Protected positive rail out — shared by the discharge/charge paths and, build-dependent, either the INA219 shunt or the divider tap |
| `OUT-` | Ground return → ESP32 `GND`, boost `IN-` |
| `IN+` / `IN-` | USB-C 5V input for charging |

`CHRG`/`STDBY` status pins exist on many TP4056 boards but **aren't wired**
in this design — charge-complete is instead inferred in firmware from
voltage + tapering current (see `firmware/src/battery_model.cpp`). Wiring
them to a spare GPIO for a hardware charge-complete signal is a documented
future upgrade, not required for this build.

## MT3608 Boost Converter

Steps the battery's 3.0–4.2V up to a stable 5V for the ESP32's `VIN` pin —
standard "power bank" circuit topology. Used identically in both builds;
this is a power-supply concern, unrelated to how the battery is sensed.

| Pin | Function |
|-----|----------|
| `IN+` | From INA219 `VIN-` *(current build)*, or directly from TP4056 `OUT+` *(voltage build)* |
| `IN-` | Ground in |
| `OUT+` | Regulated 5V out → ESP32 `VIN`/`5V` |
| `OUT-` | Ground out |

WiFi TX current spikes (up to ~400mA for tens of milliseconds) can brown out
a boost converter that only has its stock output capacitor. If you see
random resets when WiFi is active, add a 470–1000µF bulk electrolytic
capacitor across `OUT+`/`OUT-`.

## SSD1306 OLED Display *(optional, either build)*

128×64 monochrome, I2C address `0x3C`, shares the bus with the INA219 in the
current build or sits on its own I2C connection in the voltage build — no
extra GPIOs needed either way. The project is fully functional (dashboard +
3D viewer) without it; omit it to simplify the first build.

## Battery percentage algorithm

The firmware doesn't use a naive linear voltage-to-percent map — Li-ion's
discharge curve is too flat in the middle (3.7–3.9V spans roughly 30–70%) for
that to be accurate. Instead it's a hybrid of two estimates:

1. **OCV table lookup** — a piecewise-linear lookup table
   (`firmware/src/battery_model.cpp`, mirrored in
   `dashboard/src/api/batteryProfiles.ts` for the mock simulator, sourced from
   `shared/batteryProfiles.json`) mapping voltage to percent. Gives a sane
   instant estimate at boot with zero history.
2. **Coulomb counting** — integrates current over time (`mA × Δt/3600 = mAh`)
   to track net charge moved since the last calibration. More accurate under
   sustained load than voltage alone, but drifts without an anchor.

The two are blended with **recalibration anchors**: when the pack is at rest
(`|current| < 20mA` for 5+ minutes), the coulomb-counter estimate is gently
pulled toward the OCV table value. When charge-complete conditions hold
(`voltage > 4.15V` and `|current| < 50mA` for 2+ minutes), the estimate snaps
to 100%. `POST /api/calibrate` (exposed in the dashboard's Settings page)
triggers an immediate snap to the OCV estimate on demand.

**How the voltage-divider build fits into the same algorithm:** it doesn't
need a separate code path. `battery_model.cpp` takes a `{voltage, current_mA}`
reading regardless of sensor; the voltage-divider build's sensor module just
always reports `current_mA = 0`. Feed that in and the algorithm degrades
gracefully on its own: the coulomb-counting integration step contributes
nothing (zero current × time = zero mAh), and the "at rest" condition
(`|current| < 20mA`) is trivially always true, so the rest-anchor logic pulls
the estimate toward the OCV table on essentially every update — in practice
that means it tracks the voltage curve directly. No `#ifdef`, no separate
algorithm to maintain or keep in sync — one implementation correctly serves
both builds depending only on what the sensor module reports.

The full algorithm — including the exact table values and thresholds — is
unit-tested in `firmware/test/test_battery_model.cpp`, runnable without any
ESP32 hardware via `pio test -e native`.

## Multi-chemistry battery support

Everything above assumes the default Li-ion 18650 profile, but the same
sensing hardware (INA219 or voltage divider) and the same firmware work with
AA/AAA cells too — NiMH, alkaline, or lithium primary. Pick a profile on the
dashboard's Settings page (Demo mode simulates it immediately; Live mode
POSTs it to the device) — see `shared/batteryProfiles.json`, the single
source of truth consumed by both `dashboard/src/api/batteryProfiles.ts` and
`firmware/src/battery_model.cpp` (hand-transcribed into C++ since the ESP32
can't read JSON at compile time — keep both in sync if you tune a curve).

### Why chemistry matters to the algorithm

Each chemistry has its own OCV curve — Li-ion, NiMH, alkaline, and lithium
primary all discharge differently:

| Chemistry | 100% (rest) | 0% (rest) | Curve shape |
|---|---|---|---|
| Li-ion | 4.20V/cell | 3.00V/cell | Flat 3.7–3.9V through the middle |
| NiMH | 1.40V/cell | 0.90V/cell | Very flat 1.18–1.28V for most of capacity — the hardest to estimate from voltage alone |
| Alkaline | 1.60V/cell | 0.80V/cell | More gradual/linear decline — comparatively the easiest to estimate from voltage |
| Lithium Primary | 1.80V/cell | 0.90V/cell | Flat 1.5–1.7V, then a sharp drop near the end |

These are typical/approximate curves synthesized from commonly published
discharge behavior, not lab-measured for a specific brand — real accuracy
varies by manufacturer, temperature, and load. Treat them as a reasonable
starting point and use `POST /api/calibrate` (or the dashboard's "Force
recalibrate now") if the estimate drifts.

**Cell count scaling:** a profile's OCV table is per-cell; the firmware and
dashboard both scale it by the selected cell count (2 or 4 for AA/AAA — see
below) to get pack-level thresholds. `ocvVoltageToPercent()` divides the
measured pack voltage by cell count before the table lookup;
`ocvPercentToVoltage()` multiplies the looked-up per-cell voltage back out.

**Rechargeability doesn't change the algorithm.** Whether a profile has
on-board charging only changes what happens *outside* the software (see
[SAFETY.md](SAFETY.md) and the BOM's AA/AAA variant) — the coulomb-counting
+ rest-anchor math is identical either way, same as how it already degrades
gracefully for the voltage-divider build when current is always zero.

### Hardware constraints (read before wiring an AA/AAA build)

- **The MT3608 boost converter needs roughly ≥2V input to regulate
  reliably.** A single AA/AAA cell (1.0–1.6V depending on chemistry and
  charge state) is below that once even partially discharged. This is why
  every AA/AAA profile in `shared/batteryProfiles.json` only offers 2 or 4
  cells in series, never 1 — Li-ion's single-cell 3.0–4.2V is the only
  profile comfortably within the MT3608's range at 1 cell.
- **The voltage-divider's resistor values must match your pack's maximum
  voltage.** The default 100kΩ/100kΩ divider (ratio 0.5) is sized for
  single-cell Li-ion's 4.2V max, putting 2.1V on the ADC pin. A 4-cell pack
  can reach 6.4–7.2V (4× 1.6–1.8V), which through the same divider would put
  3.2–3.6V on the ESP32's ADC pin — at or over its ~3.3V limit. Recompute:
  `ratio ≤ 3.3 / (fullVoltagePerCell × cellCount)`. For a 4-cell pack up to
  7.2V, use e.g. R1=100kΩ/R2=68kΩ (ratio ≈0.40, 7.2V → 2.9V) instead of the
  default 100k/100k. The current-sensing (INA219) build doesn't need this —
  its 0–26V bus range comfortably covers any cell count here unmodified.
- **No on-board charging for any AA/AAA profile** — see
  [SAFETY.md](SAFETY.md) and the BOM's AA/AAA variant for what that changes
  in the wiring (the TP4056 stage is removed entirely; the battery holder
  feeds directly into whatever TP4056 used to feed).

## Web API

The firmware exposes this over HTTP/WebSocket once it's on WiFi (see
[FIRMWARE.md](FIRMWARE.md)); the dashboard's `LiveDataSource` consumes it,
and `MockDataSource` emits the identical shape for hardware-free demo mode.
Identical for both builds — a voltage-only device just always reports
`current_mA: 0` and `remaining_mAh` tracking the OCV estimate.

| Endpoint | Method | Purpose |
|---|---|---|
| `/ws` | WebSocket | Live telemetry push, ~1Hz |
| `/api/status` | GET | Single telemetry snapshot (polling fallback) |
| `/api/info` | GET | Firmware version, chip model, MAC, capacity, `battery_profile`, `cell_count` |
| `/api/history?range=1h\|6h\|24h\|all` | GET | Logged samples for the chosen range |
| `/api/history/csv` | GET | Full history log as a CSV download |
| `/api/config` | POST | Update any of `capacity_mAh`, `battery_profile` (`"liion"\|"nimh"\|"alkaline"\|"lithium_primary"`), `cell_count` — all optional, only provided fields change. Changing `battery_profile`/`cell_count` resets the estimate to 85% (see above); changing just `capacity_mAh` rescales to preserve the current percent. |
| `/api/calibrate` | POST | Force an immediate OCV recalibration |
