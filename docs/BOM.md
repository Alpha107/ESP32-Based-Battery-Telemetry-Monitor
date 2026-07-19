# Bill of Materials

This project can be built two ways — pick whichever matches the parts you
have (the same choice is explorable live on the dashboard's About page):

- **Current sensing (recommended)** — an INA219 measures real current in and
  out, enabling coulomb counting. ~$2–3 more, needs an I2C sensor board.
- **Voltage divider only** — two resistors, no sensor board. Cheaper and
  simpler, but the firmware falls back to a pure OCV-voltage-curve estimate
  (no coulomb counting) — see [CONNECTIONS.md](CONNECTIONS.md#battery-percentage-algorithm).

Everything else (charging/protection, the boost converter, the ESP32, the
optional OLED) is identical either way. Total cost is roughly **$30–40**
current-sensing, **$28–38** voltage-only, at typical hobbyist prices
(AliExpress/Amazon range — exact prices vary).

## Current-sensing build

| # | Part | Spec | Qty | Est. cost | Notes |
|---|------|------|-----|-----------|-------|
| 1 | MCU dev board | ESP32-WROOM-32 DevKit, 38-pin | 1 | $6–8 | Any standard breakout works; pin numbering in [CONNECTIONS.md](CONNECTIONS.md) assumes the common 38-pin layout. |
| 2 | Current/voltage sensor | INA219 breakout, I2C, 0.1Ω shunt | 1 | $2–3 | Not a plain voltage divider — this is what makes real coulomb counting possible. Default I2C address `0x40`. |
| 3 | Battery cell | 18650 Li-ion, 2600–3500mAh | 1 | $5–8 | Buy from a reputable seller — counterfeit/reclaimed 18650s are a real fire risk. See [SAFETY.md](SAFETY.md). |
| 4 | Charger + protection module | TP4056 w/ DW01A + FS8205A, USB-C variant | 1 | $1–2 | Combines charging and over-charge/discharge/current protection on one board — this is the red-heat-shrink-looking board from the original build. |
| 5 | Battery holder | Single 18650 holder with leads | 1 | $1 | Safer and more reversible than soldering directly to the cell. |
| 6 | Boost converter | MT3608-based, 5V output | 1 | $1–2 | Steps the cell's 3.0–4.2V up to a clean 5V for the ESP32's `VIN` pin. See the brownout note in [FIRMWARE.md](FIRMWARE.md). |
| 7 | Status display *(optional)* | SSD1306 0.96" I2C OLED, 128x64 | 1 | $2–3 | Shares the I2C bus with the INA219 — no extra GPIOs. Skip it for a simpler first build; the dashboard and 3D viewer don't need it. |
| 8 | Breadboard prototyping | Half+ size breadboard, jumper wires, 22AWG hookup wire | — | $5 | For the initial build-and-test stage. |
| 9 | Perfboard | Small prototyping perfboard | 1 | $2 | For the final soldered build that goes in the enclosure. |
| 10 | Enclosure hardware | M3 brass heat-set inserts + M3x8 screws ×8 | 8 | $2 | Screw-down lid — see [enclosure/battery_monitor.scad](../enclosure/battery_monitor.scad). |
| 11 | Misc | Heat shrink tubing, optional SPDT slide switch | — | $2 | A power switch between the battery and the rest of the circuit is a nice quality-of-life addition, not required. |
| 12 | Filament | PETG | — | $3 | PETG tolerates heat near the charging IC better than PLA. |

## Voltage-divider build

Identical to the above **except row 2**: swap the INA219 for two resistors.

| # | Part | Spec | Qty | Est. cost | Notes |
|---|------|------|-----|-----------|-------|
| 2 | Voltage divider | 2× 100kΩ resistor | 2 | ~$0.10 | Battery+ → R1 → ADC tap → R2 → GND. Equal values give a clean 2:1 divide; higher values reduce the divider's constant parasitic drain on the battery. |

Everything else (rows 1, 3–12) is unchanged. This is the build to pick if you
don't have an INA219 on hand and just want to check battery percentage —
see the trade-offs in [CONNECTIONS.md](CONNECTIONS.md#battery-percentage-algorithm).

## AA/AAA build variant

This project also supports AA/AAA cells (NiMH, alkaline, or lithium primary)
instead of an 18650 — pick the chemistry on the dashboard's Settings page
(see [CONNECTIONS.md#multi-chemistry-battery-support](CONNECTIONS.md#multi-chemistry-battery-support)).
It layers on top of *either* sensing build above (current or voltage-divider)
with these changes:

| Row | Li-ion version | AA/AAA version |
|---|---|---|
| 3. Battery | 18650 cell, $5–8 | 2× or 4× AA/AAA cells (NiMH ~$2–3/cell, alkaline ~$1/cell, lithium primary ~$2/cell) |
| 4. Charger + protection | TP4056 module, $1–2 | **Removed entirely** — no on-board charging for any AA/AAA chemistry. NiMH charges externally in a dedicated NiMH charger; alkaline/lithium primary are never rechargeable. See [SAFETY.md](SAFETY.md). |
| 5. Battery holder | Single 18650 holder | 2-cell or 4-cell AA/AAA holder (match your form factor) |
| 6. Boost converter | MT3608, works from single-cell 3.0–4.2V | Same MT3608, but **requires ≥2 cells in series** — a single AA/AAA (1.0–1.6V) is below its reliable input range. Use 4 cells for headroom; 2 is workable but marginal near depletion. |

With the TP4056 removed, the battery holder wires directly into whatever the
TP4056 used to feed (the INA219's `VIN+`, or the voltage divider's `TOP` +
the boost converter's `IN+`) — see the wiring notes in
[CONNECTIONS.md](CONNECTIONS.md#multi-chemistry-battery-support). Rows 1, 2 (or
2-substitute), 7–12 are otherwise unchanged. Total AA/AAA build cost is
roughly **$20–35** depending on chemistry and cell count — often cheaper
than the Li-ion build since it drops the TP4056 and 18650 holder.

## Substitutions

- **INA219 → INA226**: drop-in upgrade for better accuracy at higher cost. The
  firmware's `sensor_ina219.cpp` would need its driver swapped
  (`Adafruit_INA226` has an equivalent API).
- **TP4056 → any single-cell Li-ion charger/protection combo board**: fine as
  long as it exposes `BAT+/BAT-` and a protected `OUT+/OUT-` pair.
- Skip the OLED entirely — the project is fully functional without it.

## Why these choices

A plain resistor voltage divider is cheaper but only gives you voltage — the
ESP32's ADC is also fairly noisy and nonlinear, and voltage alone is a poor
proxy for charge state on Li-ion's flat mid-discharge curve. The INA219 gives
real bidirectional current sensing over I2C for a couple of dollars more,
which is what enables the coulomb-counting half of the percentage algorithm
in [CONNECTIONS.md](CONNECTIONS.md#battery-percentage-algorithm). Both are
legitimate choices — the voltage-divider build is a real, working simplification,
not a lesser "todo" version.
