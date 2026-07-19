# Wiring Diagram

This project can be built two ways — **current sensing** (recommended, INA219)
or **voltage divider only** (simpler, cheaper, no coulomb counting). Both are
documented below. The same data lives in
[shared/componentSpecs.json](../shared/componentSpecs.json) as structured
JSON, tagged per build (`"profile": "current" | "voltage" | "both"`) — that
file is what the 3D viewer's click-to-inspect panel and the dashboard's About
page (with its own build-mode toggle) read from, so none of these ever drift
apart. See [BOM.md](BOM.md) for the parts list and
[CONNECTIONS.md](CONNECTIONS.md#battery-percentage-algorithm) for how the
firmware handles both.

## Current-sensing build (recommended)

### Power path

```mermaid
flowchart LR
    BAT["18650 Cell"] -->|"+"| TP["TP4056\nCharger + Protection"]
    BAT -->|"-"| TP
    TP -->|"OUT+ (protected rail)"| INA["INA219\nVIN+ → VIN-"]
    INA -->|"shunt output"| BOOST["MT3608\nBoost Converter"]
    BOOST -->|"5V"| ESP["ESP32\nVIN / 5V"]
    USB["USB-C 5V"] -->|"charging in"| TP
    TP -->|"OUT-"| GND[("Common GND")]
    BOOST -->|"OUT-"| GND
    ESP -->|"GND"| GND
```

The INA219 sits **in series on the positive rail**, between the battery's
protected output and the boost converter's input. This is what lets a single
sensor see both discharge current (battery → load) and charge current
(USB → battery) as one signed value — positive means discharging, negative
means charging. See `firmware/src/battery_model.cpp` for how that sign
convention feeds the percentage algorithm.

### I2C bus

```mermaid
flowchart LR
    ESP["ESP32\nGPIO21 (SDA) / GPIO22 (SCL)"] --- INA["INA219\n0x40"]
    ESP --- OLED["SSD1306 OLED (optional)\n0x3C"]
```

Both the INA219 and the optional OLED share the same two I2C pins — no extra
GPIOs needed for the display.

### Full connection table

| From | To | Signal | Wire color (suggested) |
|------|----|--------|------------------------|
| Battery `+` | TP4056 `BAT+` | Cell positive | Red |
| Battery `-` | TP4056 `BAT-` | Cell negative | Black |
| TP4056 `OUT+` | INA219 `VIN+` | Protected battery rail → current shunt | Red |
| INA219 `VIN-` | Boost `IN+` | Shunt output → boost input | Red |
| Boost `OUT+` | ESP32 `VIN` / `5V` | Regulated 5V system power | Red |
| TP4056 `OUT-` | ESP32 `GND` (common ground) | Ground return | Black |
| ESP32 `3V3` | INA219 `VCC` | I2C device power | Orange |
| ESP32 `GPIO21` | INA219 `SDA` | I2C data | Blue |
| ESP32 `GPIO22` | INA219 `SCL` | I2C clock | Yellow |
| ESP32 `GPIO21` | OLED `SDA` *(optional)* | I2C data, shared bus | Blue |
| ESP32 `GPIO22` | OLED `SCL` *(optional)* | I2C clock, shared bus | Yellow |
| ESP32 `GPIO0` | — | BOOT button (on-board) — long-press clears saved WiFi | — |
| ESP32 `GPIO2` | — | On-board status LED — see [FIRMWARE.md](FIRMWARE.md) | — |

### ⚠ Polarity warnings

- **Never swap `BAT+`/`BAT-` on the TP4056.** Reverse polarity into a Li-ion
  cell's protection circuit can destroy the protection IC and, in the worst
  case, cause a fire. Double-check with a multimeter before connecting the
  cell for the first time.
- **INA219 orientation matters.** `VIN+` must face the battery/TP4056 side
  and `VIN-` must face the boost converter/load side — this is what makes
  the current sign convention (`positive = discharging`) correct. Swap them
  and every reading in the dashboard will show inverted charge/discharge
  status.
- **Confirm the boost converter's output is set to 5.0V** with a multimeter
  *before* connecting it to the ESP32's `VIN` pin — most MT3608 modules ship
  with an adjustable trimpot that is not pre-set to 5V.

## Voltage-divider build (simpler alternative)

No sensor board — just two resistors tapped into an ADC pin. Everything else
(charging/protection, boost converter, ESP32, optional OLED) is identical to
the current-sensing build above.

### Power + sensing path

```mermaid
flowchart LR
    BAT["18650 Cell"] -->|"+"| TP["TP4056\nCharger + Protection"]
    BAT -->|"-"| TP
    TP -->|"OUT+ (protected rail)"| BOOST["MT3608\nBoost Converter"]
    TP -->|"OUT+ (tap)"| DIV["Divider\nR1 100kΩ / R2 100kΩ"]
    DIV -->|"midpoint"| ADC["ESP32\nGPIO34 (ADC)"]
    BOOST -->|"5V"| ESP["ESP32\nVIN / 5V"]
    USB["USB-C 5V"] -->|"charging in"| TP
    TP -->|"OUT-"| GND[("Common GND")]
    DIV -->|"R2 bottom"| GND
    BOOST -->|"OUT-"| GND
    ESP -->|"GND"| GND
```

Note the battery rail now goes **directly** to the boost converter (no sensor
in series) — the divider is a passive tap off the same rail, not something
current flows through on its way anywhere.

### Full connection table

| From | To | Signal | Wire color (suggested) |
|------|----|--------|------------------------|
| Battery `+` | TP4056 `BAT+` | Cell positive | Red |
| Battery `-` | TP4056 `BAT-` | Cell negative | Black |
| TP4056 `OUT+` | Boost `IN+` | Protected battery rail direct to boost (no sensor in series) | Red |
| TP4056 `OUT+` | Divider `TOP` (R1) | Protected battery rail into the divider | Red |
| Divider `TAP` | ESP32 `GPIO34` | Divided voltage into ADC | Blue |
| Divider `BOTTOM` (R2) | ESP32 `GND` | Divider ground reference | Black |
| Boost `OUT+` | ESP32 `VIN` / `5V` | Regulated 5V system power | Red |
| TP4056 `OUT-` | ESP32 `GND` (common ground) | Ground return | Black |
| ESP32 `GPIO21` | OLED `SDA` *(optional)* | I2C data, shared bus | Blue |
| ESP32 `GPIO22` | OLED `SCL` *(optional)* | I2C clock, shared bus | Yellow |

### ⚠ Notes specific to this build

- **Use equal-value resistors** (e.g. 100kΩ/100kΩ) for a clean 2:1 divide —
  a fully charged cell (4.2V) then reads as ~2.1V at the ADC pin, safely
  inside the ESP32's ~3.3V range. Don't skip the divider and wire the battery
  straight into an ADC pin — 4.2V can exceed what the pin is rated for.
- **GPIO34 is input-only** on most ESP32 devkits (no internal pull-up/down) —
  fine here since it's just reading the divider's midpoint, but it can't be
  repurposed as an output.
- Expect to calibrate: the ESP32's ADC is nonlinear near the rails and varies
  chip to chip. The firmware uses `analogReadMilliVolts()` (factory
  calibration) as a starting point, not a guarantee of lab-grade accuracy.

## AA/AAA variant (either build above)

Swapping the 18650 for AA/AAA cells (NiMH/alkaline/lithium primary) is a
small, mechanical change to whichever wiring above you're using — it doesn't
introduce a third diagram, just removes one stage:

- **Delete the TP4056 entirely.** No AA/AAA profile in this project has
  on-board charging (see [SAFETY.md](SAFETY.md)) — there's nothing for it to
  charge.
- **The AA/AAA holder's `+` lead goes wherever TP4056 `OUT+` used to go** —
  straight into the INA219's `VIN+` (current build) or the divider's `TOP` +
  boost `IN+` (voltage build).
- **The holder's `−` lead goes wherever TP4056 `OUT-` used to go** — the
  common ground, same as before.
- Everything downstream (INA219/divider → boost → ESP32, I2C to the optional
  OLED) is byte-for-byte identical to the tables above.
- Use a **2-cell or 4-cell holder**, never 1 — see the boost-converter
  input-voltage constraint in
  [CONNECTIONS.md#multi-chemistry-battery-support](CONNECTIONS.md#multi-chemistry-battery-support).
  If you're on the voltage-divider build, also re-check the divider resistor
  values there — the default 100kΩ/100kΩ pair is sized for single-cell
  Li-ion and can put too much voltage on the ADC pin with 4 cells in series.

See [SAFETY.md](SAFETY.md) for full battery handling guidance — Li-ion and
AA/AAA have very different risk profiles — before you connect a real cell,
regardless of which build you choose.
