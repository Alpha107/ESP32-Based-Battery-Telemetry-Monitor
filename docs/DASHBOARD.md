# Dashboard Guide

The web app in `dashboard/` is React + TypeScript + Vite + Tailwind, and
includes both the telemetry dashboard and the interactive 3D viewer as
routes in one app.

## Run it locally

```bash
cd dashboard
npm install
npm run dev
```

Opens at `http://localhost:5173` in **Demo mode** by default — a fully
simulated battery discharge/charge cycle, no hardware required. This is the
easiest way to explore the whole project (dashboard, 3D viewer, settings)
before you've built any hardware at all.

## Live vs. Demo mode

The `ConnectionPanel` at the top of the dashboard has a **Demo / Live**
toggle:

- **Demo** (default): `MockDataSource` (`src/api/mockDataSource.ts`)
  simulates a plausible battery curve client-side — no network calls.
- **Live**: `LiveDataSource` (`src/api/liveDataSource.ts`) connects to a real
  device's WebSocket (`ws://<host>/ws`, falling back to polling
  `/api/status`). Enter the device's IP or `batterymonitor.local` when you
  switch to Live.

## Pause / resume

The ⏸ button next to the Demo/Live toggle freezes the active data source —
in Demo mode it stops the simulation's tick entirely (no CPU work, no state
change, not just a display freeze), and in Live mode it closes the
WebSocket/stops polling without losing the configured device address. The
status pill shows **Paused** while stopped; press ▶ to pick back up where it
left off. Useful for leaving the dashboard open without it constantly
re-rendering, or for freezing a reading to inspect it.

Both implement the same `DataSource` interface
(`src/api/dataSource.ts`) and emit the identical `TelemetrySample` shape
(`src/types/telemetry.ts`), so every component downstream — gauges, charts,
the 3D viewer — works identically regardless of which one is active.

## Build for the device

```bash
npm run build
```

Outputs to `dashboard/dist/`. This is what gets copied into
`firmware/data/dashboard/` and flashed to the ESP32's LittleFS partition —
see [FIRMWARE.md](FIRMWARE.md#build-and-flash) for the full flash
workflow. The build is code-split so the 3D viewer (`three.js` +
`@react-three/fiber`) only loads when you actually navigate to `/viewer`,
keeping the base dashboard bundle smaller for the ESP32's limited flash.

## Pages

| Route | Purpose |
|---|---|
| `/` | Live gauge, status badge, stat tiles, history chart |
| `/viewer` | Interactive 3D scene of the physical build — click any part for its specs/pinout |
| `/settings` | Battery capacity config, force-recalibrate, CSV history export |
| `/about` | Project summary and Li-ion safety notice |

## Talking to a real device from the dev server

Running `npm run dev` on your laptop while a real ESP32 is on the same LAN
works out of the box — the firmware's `web_server.cpp` sets permissive CORS
headers (`Access-Control-Allow-Origin: *`) specifically so cross-origin
`fetch`/WebSocket calls from a dev server on a different port succeed. No
extra configuration needed; just switch to Live mode and enter the device's
address.
