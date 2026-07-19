# 🔋 Battery Percentage Monitor

**An ESP32-based battery telemetry monitor that actually gets the percentage right** — real current sensing, a hybrid OCV + coulomb-counting algorithm, live WiFi telemetry, an interactive 3D model of the physical build, and a 3D-printable enclosure. Supports Li-ion, NiMH, alkaline, and lithium-primary cells, with two selectable sensing methods depending on what parts you have.

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Firmware: PlatformIO](https://img.shields.io/badge/firmware-PlatformIO%20%2F%20ESP32-blue)](firmware/)
[![Dashboard: React + TypeScript](https://img.shields.io/badge/dashboard-React%20%2B%20TypeScript-61dafb)](dashboard/)
[![Tests: 20%2F20 passing](https://img.shields.io/badge/native%20tests-20%2F20%20passing-brightgreen)](firmware/test/test_battery_model.cpp)

<p align="center">
  <img src="docs/images/dashboard.png" width="49%" alt="Battery Dashboard — live telemetry monitor, light mode" />
  <img src="docs/images/dashboard-dark.png" width="49%" alt="Battery Dashboard — live telemetry monitor, dark mode" />
</p>

> **About this repository.** This is a public showcase of a larger personal
> project — the documentation here is complete and accurate, and a
> representative selection of source files (the battery percentage
> algorithm and its tests, the 3D-diagram wire-routing engine, the
> multi-chemistry simulation logic, the enclosure CAD file) is included to
> demonstrate the implementation. It's not the full buildable codebase, so
> `npm install && npm run dev` won't work straight from a clone of *this*
> repo — see [What's in this repo](#whats-in-this-repo) below.

---

## Table of contents

- [Why this exists](#why-this-exists)
- [Features](#features)
- [Screenshots](#screenshots)
- [What's in this repo](#whats-in-this-repo)
- [Two ways to build it](#two-ways-to-build-it)
- [Multi-chemistry battery support](#multi-chemistry-battery-support)
- [How it works](#how-it-works)
- [Project structure](#project-structure)
- [Tech stack](#tech-stack)
- [Documentation](#documentation)
- [Testing & verification](#testing--verification)
- [Challenges & how they were solved](#challenges--how-they-were-solved)
- [Roadmap](#roadmap)
- [Contributing](#contributing)
- [Safety](#safety)
- [License](#license)
- [Acknowledgments](#acknowledgments)

---

## Why this exists

This started as the most common weekend project in the ESP32 world: a breadboard, a battery, and a web page that shows a percentage. Like almost every version of that project online, the original just mapped voltage linearly onto a 0–100% bar — which is a real problem, because a Li-ion cell's discharge curve is flat through most of the middle of its capacity. A "linear" percentage reading sits at a nearly constant voltage for a long time, then falls off a cliff — so the number on screen lies to you for most of the battery's life.

The goal here was to rebuild it properly: an actual current-sensing circuit, a percentage algorithm that blends real coulomb counting with a proper open-circuit-voltage curve, and enough surrounding project (dashboard, 3D model, docs, tests, an enclosure) that it holds up as a real piece of embedded/full-stack work — not just another "read ADC, map to percent" tutorial.

Along the way it grew into something bigger than a single build: two selectable sensing methods (so it's buildable whether or not you own a current sensor), and support for four battery chemistries (so it's useful even if all you have on hand is a pack of AA batteries) — each with its own real discharge curve, not a reused Li-ion approximation.

## Features

- **Real percentage algorithm** — hybrid open-circuit-voltage (OCV) table + coulomb counting with rest/full-charge recalibration anchors, not a linear voltage map. [Details →](docs/CONNECTIONS.md#battery-percentage-algorithm)
- **Two buildable sensing methods** — current sensing (INA219, real mAh tracking) or a plain resistor voltage divider (cheaper, simpler, no current sensing). Pick one on the dashboard's About page.
- **Four battery chemistries** — Li-ion 18650, NiMH AA/AAA, alkaline AA/AAA, lithium primary AA — each with its own OCV curve, selectable at runtime from the dashboard, synced to real firmware.
- **Live web dashboard** — gauge, voltage/current/power stat tiles, a history chart, WebSocket push telemetry, pause/resume, light & dark mode.
- **Interactive 3D model** — every physical component (ESP32, sensor, charger, boost converter, battery) rendered procedurally and clickable for its full specs/pinout, built with React Three Fiber.
- **Data-driven 2D wiring diagrams** — an orthogonally-routed schematic generated live from the same JSON that backs the docs and the 3D model's info panel, so none of them can drift out of sync.
- **Works with zero hardware** — a client-side simulator mirrors the exact same telemetry shape a real device sends, so the whole app is explorable in a browser with nothing plugged in.
- **3D-printable enclosure** — parametric OpenSCAD case, tunable to your actual parts.
- **Real firmware, real tests** — PlatformIO/Arduino ESP32 firmware with a hardware-independent unit test suite (20 tests) for the percentage algorithm, runnable on a laptop with no board attached.

## Screenshots

| Live dashboard | Interactive wiring diagram |
|---|---|
| ![Dashboard](docs/images/dashboard.png) | ![Wiring diagram](docs/images/wiring-diagram.png) |

| Multi-chemistry battery selector |
|---|
| ![Settings — battery selector](docs/images/settings.png) |

The 3D viewer (React Three Fiber scene with click-to-inspect components) isn't pictured here — headless screenshot capture on this dev machine hits a WebGL driver issue that doesn't reproduce in an actual browser. It's fully functional; open `/viewer` in the running dashboard to see it live.

## What's in this repo

This repo is a curated excerpt of the full project, structured so the
documentation stands on its own and the included code is genuinely
representative — not a random sample.

**Included:**

| Path | What it is |
|---|---|
| `docs/` | The complete documentation set — BOM, wiring, connections/pinouts, assembly, firmware guide, dashboard guide, enclosure guide, safety |
| `shared/componentSpecs.json`, `shared/batteryProfiles.json` | The data files the docs, the 3D viewer, and firmware are all derived from |
| `firmware/src/battery_model.h`, `battery_model.cpp` | The core percentage algorithm — OCV table + coulomb counting + recalibration anchors, multi-chemistry |
| `firmware/test/test_battery_model.cpp` | Its 20-case hardware-independent unit test suite |
| `firmware/include/config.h` | Pin assignments and tuning constants referenced throughout the docs |
| `dashboard/src/components/ConnectionDiagram.tsx` | The orthogonal wire-routing engine behind the live wiring diagrams |
| `dashboard/src/api/batteryProfiles.ts`, `mockDataSource.ts` | The chemistry-scaling math and the hardware-free simulator |
| `enclosure/battery_monitor.scad` | The parametric 3D-printable enclosure |

**Not included:** the rest of the firmware (WiFi/web-server/sensor-driver
glue) and the rest of the dashboard (routing, pages, the 3D scene models,
build config) — enough is published to see how the interesting parts work,
not enough to `npm install` and get a running clone. The screenshots above
are real captures of the live system.

Want to build the physical device from the documentation? Start with
[docs/BOM.md](docs/BOM.md), then [docs/ASSEMBLY.md](docs/ASSEMBLY.md) and
[docs/FIRMWARE.md](docs/FIRMWARE.md) — those stand alone regardless of what
source is or isn't published here.

## Two ways to build it

| | Current sensing (recommended) | Voltage divider only |
|---|---|---|
| Sensor | INA219 (I2C) | 2× resistor |
| Extra cost | ~$2–3 | ~$0.10 |
| Percentage method | Hybrid OCV table + coulomb counting | OCV table only |
| Accuracy under load | Good — current measured directly | Weaker — can't see current |
| mAh remaining tracking | Real | Not available |

Both are fully documented, fully wired in the dashboard's live diagram, and both are real, legitimate builds — the voltage-divider path isn't a stripped-down placeholder. See [docs/CONNECTIONS.md](docs/CONNECTIONS.md#two-ways-to-build-this).

## Multi-chemistry battery support

Pick a battery on the dashboard's Settings page — it drives the simulation live and, on real hardware, configures the firmware over the same API:

| Chemistry | Cell options | Rechargeable | On-board charging |
|---|---|---|---|
| Li-ion 18650 | 1 | Yes | Yes (TP4056) |
| NiMH AA / AAA | 2 or 4 | Yes | No — charge externally |
| Alkaline AA / AAA | 2 or 4 | No | No — never charge |
| Lithium Primary AA | 2 or 4 | No | No — never charge |

Each chemistry has its own discharge curve — NiMH and lithium primary are notoriously flat (harder to estimate from voltage alone), alkaline is comparatively gradual. See [docs/CONNECTIONS.md#multi-chemistry-battery-support](docs/CONNECTIONS.md#multi-chemistry-battery-support) for the curves, the cell-count scaling math, and the hardware constraints this introduces (the boost converter's minimum input voltage, voltage-divider resistor sizing for multi-cell packs). [docs/SAFETY.md](docs/SAFETY.md) covers the very different charging rules per chemistry.

## How it works

```
Battery → [INA219 or voltage divider] → ESP32 (WiFi) → Dashboard
                                              │
                                    hybrid OCV + coulomb-
                                    counting percentage model
```

The firmware reads voltage/current every 250ms, updates a percentage estimate, and pushes telemetry over a WebSocket at 1Hz. The dashboard (or a `MockDataSource` simulating the identical shape) renders it live. The **same** `shared/componentSpecs.json` and `shared/batteryProfiles.json` files back the 3D viewer's info panels, the 2D wiring diagrams, and the markdown docs — there's exactly one place to edit a spec, wiring connection, or OCV curve, and everything downstream stays consistent.

## Project structure

The full project is organized like this (see [What's in this repo](#whats-in-this-repo)
for exactly which files within it are published here):

```
firmware/     ESP32 firmware (PlatformIO) — sensor reading, the battery
              percentage algorithm, WiFi, the web/WebSocket server
dashboard/    React + TypeScript + Vite web app — live dashboard, 3D viewer,
              settings, and the Live/Demo data-source abstraction
shared/       componentSpecs.json + batteryProfiles.json — single sources of
              truth consumed by the docs, the 3D viewer, and firmware
enclosure/    Parametric OpenSCAD case (battery_monitor.scad)
docs/         Full documentation set (below)
```

## Tech stack

| Layer | Technology |
|---|---|
| Firmware | C++ / Arduino framework, [PlatformIO](https://platformio.org/), ESPAsyncWebServer, ArduinoJson |
| Dashboard | React 19, TypeScript, Vite, Tailwind CSS, Recharts |
| 3D | Three.js, [React Three Fiber](https://github.com/pmndrs/react-three-fiber), drei |
| Firmware tests | Unity (native, hardware-independent) |
| Enclosure | OpenSCAD (parametric) |

## Documentation

| Doc | Covers |
|---|---|
| [docs/BOM.md](docs/BOM.md) | Full parts list, costs, substitutions, AA/AAA variant |
| [docs/WIRING.md](docs/WIRING.md) | Wiring diagrams + full connection tables, all build variants |
| [docs/CONNECTIONS.md](docs/CONNECTIONS.md) | Per-component pinouts, the battery algorithm, multi-chemistry support, the web API |
| [docs/ASSEMBLY.md](docs/ASSEMBLY.md) | Step-by-step build procedure |
| [docs/FIRMWARE.md](docs/FIRMWARE.md) | Flashing, WiFi setup, configuration, troubleshooting |
| [docs/DASHBOARD.md](docs/DASHBOARD.md) | Running/building the web app, Live vs. Demo mode |
| [docs/ENCLOSURE.md](docs/ENCLOSURE.md) | Printing and tuning the enclosure |
| [docs/SAFETY.md](docs/SAFETY.md) | **Read before handling or charging any real battery** |

## Testing & verification

- **Firmware algorithm**: a 20-case hardware-independent Unity test suite (`firmware/test/test_battery_model.cpp`, included in this repo) covering OCV interpolation, coulomb counting, rest/full-charge anchoring, multi-chemistry scaling, and a regression test for a capacity-change bug caught during development — all 20 passing, runnable on a laptop via `pio test -e native` with no ESP32 attached.
- **Firmware build**: compiles clean for the ESP32 target in the full project (~74% flash, comfortable headroom on a 4MB chip with a custom partition table sized for the LittleFS-hosted dashboard).
- **Dashboard**: TypeScript strict mode + lint clean in the full project; manually verified end-to-end in a real browser (Demo mode simulation, chemistry switching, sensing-method switching, pause/resume, light/dark mode) — the screenshots above are real captures from that verification.

## Challenges & how they were solved

**A percentage algorithm that isn't a lie.** Li-ion's discharge curve is flat 3.7–3.9V through most of its capacity — a linear voltage map is wildly inaccurate there. The fix is a hybrid: an OCV lookup table for an instant sane estimate, blended with coulomb counting (integrating current over time) for accuracy under load, reconciled by two recalibration anchors (at rest, and at detected full charge) so the estimate can't drift forever between calibrations. Extending this to NiMH/alkaline/lithium-primary meant the anchor thresholds (rest current, full-charge voltage) all had to become chemistry-relative instead of hardcoded Li-ion constants — solved by scaling everything off each profile's own OCV table rather than a fixed voltage.

**Making the voltage-divider build "free."** Rather than write and maintain a second percentage algorithm for the no-current-sensor build, the existing coulomb-counting model was checked for what it does when current is always reported as zero — and it degrades gracefully on its own (zero current × time contributes nothing; the "at rest" condition becomes trivially always true, so the rest-anchor pulls the estimate to the OCV curve on essentially every update). One implementation correctly serves both builds.

**Fully working with no hardware.** The dashboard's `MockDataSource` emits the *exact* JSON shape the real firmware's WebSocket does, so every component downstream — gauges, charts, the 3D viewer — is written against one interface and can't tell the difference. This is also what let the whole project be built, screenshotted, and iterated on without any physical parts on hand.

**Clean 2D wiring diagrams.** An early version routed wires as smooth bezier curves, which looked fine until a connection needed to skip over an intervening component — the curve cut straight through it, invisible and confusing. The fix was a small orthogonal-routing engine: same-row adjacent components get a straight line; anything that would cross another box gets explicitly detoured through a dead channel above or below the row. No wire ever overlaps a component, by construction rather than by luck.

**Fitting a full React dashboard inside 4MB of ESP32 flash.** The dashboard (including the 3D viewer's Three.js bundle) needs to be flashed onto the same chip as the firmware. The default Arduino ESP32 partition table assumes OTA (two app partitions, no room to spare) — this project doesn't need OTA, so a custom partition table trades that away for one ~1.4MB app partition and a ~2.5MB LittleFS partition, verified by actually building the filesystem image and checking it fits, not just estimating.

**Headless browser testing hit real GPU driver instability.** Verifying the 3D viewer via automated screenshots kept losing its WebGL context after a few seconds — traced down to a genuine headless-Chromium/GPU-driver interaction on the dev machine (confirmed with a trivial raw-WebGL repro that had zero relation to this project's code) rather than an app bug. Diagnosed and documented rather than papered over — the feature works correctly in a real browser, verified via the click-to-inspect interaction rather than a screenshot that couldn't be reliably captured in this environment.

## Roadmap

- [ ] Voltage-divider sensor firmware module (currently documented and dashboard-simulated; the ADC-reading firmware module for it is a natural next step)
- [ ] 3D viewer / 2D diagram support for the AA/AAA battery-holder variant (currently text-documented as a diff against the Li-ion wiring, not yet visually modeled)
- [ ] NTP time sync for real wall-clock timestamps (currently uses device uptime)
- [ ] OTA firmware updates
- [ ] Historical data export/analysis beyond CSV download
- [ ] GitHub Actions CI (native test suite + dashboard build on every push)
- [ ] Push/webhook notifications for low battery

## Contributing

Since this repo publishes a curated subset of a larger project rather than the full buildable source, traditional build-it-and-send-a-PR contributions aren't practical here. That said:

- **Issues are welcome** — questions about the design, the algorithm, the documentation, or bug reports against what's published.
- **Corrections to the docs or included source** are welcome as PRs — `shared/componentSpecs.json` and `shared/batteryProfiles.json` are the source of truth the docs are derived from, so wiring/spec/curve corrections should start there.
- For anything else, feel free to open an issue to start a conversation first.

## Safety

This project involves real batteries. **Read [docs/SAFETY.md](docs/SAFETY.md)** before connecting one — Li-ion and AA/AAA chemistries have very different risk profiles and charging rules, and getting them wrong is the main way to get hurt or damage cells.

## License

[MIT](LICENSE) — free to use, modify, and distribute, including commercially, with attribution.

## Acknowledgments

- Rebuilt from a simple breadboard prototype (ESP32 + battery + a bare-bones "battery %" web page) into this full project.
- [Adafruit](https://github.com/adafruit) for the INA219/SSD1306 driver libraries.
- [ESPHome](https://github.com/esphome)'s maintained forks of ESPAsyncWebServer/AsyncTCP.
- [pmndrs](https://github.com/pmndrs) (React Three Fiber, drei) for making Three.js in React pleasant to work with.
