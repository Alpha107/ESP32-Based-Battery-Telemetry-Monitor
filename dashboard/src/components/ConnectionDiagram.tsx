import { getComponentsForProfile, getWiringForProfile } from "../three/useComponentSpecs";
import type { BuildProfile, WiringEntry } from "../types/componentSpecs";

type Edge = "left" | "right" | "top" | "bottom";
interface Box {
  x: number;
  y: number;
  w: number;
  h: number;
  label: string;
}
interface Pin {
  dx: number;
  dy: number;
  edge: Edge;
}
interface Point {
  x: number;
  y: number;
}

// Hand-tuned 2D schematic layout — deliberately separate from the 3D scene's
// layout (SceneLayout.tsx), which mirrors physical breadboard placement.
// This one mirrors electrical signal flow instead: power left-to-right,
// I2C/ADC branching off the ESP32. Pin names below must match the `pin`
// values in shared/componentSpecs.json exactly (including spaces/slashes)
// since wiring lookups are driven by that file, not hardcoded here.
//
// The "sensor slot" (x: 470) holds either the INA219 box or the Voltage
// Divider box depending on which build is selected — same position in both
// so toggling between them doesn't reflow the rest of the diagram.
const BOXES: Record<string, Box> = {
  battery: { x: 20, y: 230, w: 130, h: 80, label: "18650 Cell" },
  tp4056: { x: 220, y: 230, w: 160, h: 80, label: "TP4056\nCharger + Protection" },
  ina219: { x: 470, y: 230, w: 160, h: 90, label: "INA219\nCurrent/Voltage Sensor" },
  divider: { x: 470, y: 230, w: 160, h: 90, label: "Voltage Divider\nR1 100kΩ / R2 100kΩ" },
  boost: { x: 700, y: 230, w: 160, h: 80, label: "MT3608\nBoost Converter" },
  esp32: { x: 950, y: 130, w: 210, h: 330, label: "ESP32-WROOM-32" },
  oled: { x: 950, y: 20, w: 210, h: 90, label: "SSD1306 OLED (optional)" },
};

// All "row" boxes share y=230, with positive-rail pins at dy=24 (y=254) and
// negative/return pins at dy=60 (y=290) — exact alignment is what lets the
// power chain render as pure straight horizontal lines with no bend at all.
const PINS: Record<string, Record<string, Pin>> = {
  battery: {
    "+": { dx: 130, dy: 24, edge: "right" },
    "-": { dx: 130, dy: 60, edge: "right" },
  },
  tp4056: {
    "BAT+": { dx: 0, dy: 24, edge: "left" },
    "BAT-": { dx: 0, dy: 60, edge: "left" },
    "OUT+": { dx: 160, dy: 24, edge: "right" },
    "OUT-": { dx: 160, dy: 60, edge: "right" },
  },
  ina219: {
    "VIN+": { dx: 0, dy: 24, edge: "left" },
    "VIN-": { dx: 160, dy: 24, edge: "right" },
    VCC: { dx: 24, dy: 90, edge: "bottom" },
    SDA: { dx: 80, dy: 90, edge: "bottom" },
    SCL: { dx: 136, dy: 90, edge: "bottom" },
  },
  divider: {
    TOP: { dx: 0, dy: 24, edge: "left" },
    TAP: { dx: 80, dy: 90, edge: "bottom" },
    BOTTOM: { dx: 24, dy: 90, edge: "bottom" },
  },
  boost: {
    "IN+": { dx: 0, dy: 24, edge: "left" },
    "OUT+": { dx: 160, dy: 24, edge: "right" },
  },
  esp32: {
    "VIN / 5V": { dx: 0, dy: 30, edge: "left" },
    "3V3": { dx: 0, dy: 85, edge: "left" },
    GPIO21: { dx: 0, dy: 140, edge: "left" },
    GPIO22: { dx: 0, dy: 195, edge: "left" },
    GND: { dx: 0, dy: 250, edge: "left" },
    GPIO34: { dx: 0, dy: 305, edge: "left" },
  },
  oled: {
    SDA: { dx: 55, dy: 90, edge: "bottom" },
    SCL: { dx: 155, dy: 90, edge: "bottom" },
  },
};

const ROW_BOX_IDS = ["battery", "tp4056", "ina219", "divider", "boost"];
// Slot index along the row — ina219/divider share a slot since only one is
// ever visible at once. Used to tell "adjacent" (safe for a direct straight
// line) from "skips a box" (needs to detour around it) connections.
const ROW_SLOT: Record<string, number> = {
  battery: 0,
  tp4056: 1,
  ina219: 2,
  divider: 2,
  boost: 3,
};

function isRowBox(id: string): boolean {
  return ROW_BOX_IDS.includes(id);
}

function pinPoint(componentId: string, pinName: string): (Point & { edge: Edge }) | null {
  const box = BOXES[componentId];
  const pin = PINS[componentId]?.[pinName];
  if (!box || !pin) return null;
  return { x: box.x + pin.dx, y: box.y + pin.dy, edge: pin.edge };
}

function parseRef(ref: string): [string, string] {
  const i = ref.indexOf(".");
  return [ref.slice(0, i), ref.slice(i + 1)];
}

// Detour above the row (between the OLED and the row of sensing/power
// boxes) used when two row boxes are wired but aren't adjacent — e.g. the
// voltage build's TP4056→boost wire skips over the divider box. Routing
// above keeps it clear of both the divider box and the below-row channel
// bus (see below), rather than adding a fifth lane down there.
const SKIP_DETOUR_Y = 200;

// Below-row channel + vertical bus used for any wire connecting a row box's
// bottom-edge pin (VCC/SDA/SCL/TAP/BOTTOM) or TP4056's ground return to the
// ESP32 — these would otherwise have to cut across the boost converter's
// box. Every such wire gets a slightly offset lane so parallel runs stay
// visually distinct instead of drawing on top of each other.
const CHANNEL_Y_BASE = 350;
const CHANNEL_LANE_STEP = 7;
const BUS_X_BASE = 936;
const BUS_LANE_STEP = 7;

// Short jog for the one wire that crosses from the row into the ESP32 at a
// different height but between adjacent boxes (boost → ESP32 VIN) — a
// single bend through the empty gap between them.
const JOG_MID_X = 905;

// ESP32 ↔ OLED both sit in the same x-range (OLED directly above ESP32), so
// their I2C wires exit ESP32 to the left, rise through the gap between the
// two boxes, then come back in from below into the OLED's bottom pins.
const OLED_STUB_X_BASE = 870;
const OLED_STUB_X_STEP = 12;
const OLED_GAP_Y_BASE = 118;
const OLED_GAP_Y_STEP = -6;

interface RoutedWire {
  key: string;
  points: Point[];
  color: string;
  title: string;
}

function routeWires(wiring: WiringEntry[]): RoutedWire[] {
  let channelLane = 0;
  let oledLane = 0;

  return wiring.flatMap((w, i) => {
    const [fromComp, fromPin] = parseRef(w.from);
    const [toComp, toPin] = parseRef(w.to);
    const start = pinPoint(fromComp, fromPin);
    const end = pinPoint(toComp, toPin);
    if (!start || !end) return [];

    const title = `${w.signal} (${w.from} → ${w.to})`;
    const color = WIRE_COLORS[w.color] ?? w.color;
    let points: Point[];

    if (isRowBox(fromComp) && isRowBox(toComp)) {
      if (Math.abs(ROW_SLOT[fromComp] - ROW_SLOT[toComp]) === 1) {
        // Adjacent boxes, same pin height (y=254) — a plain straight line.
        points = [start, end];
      } else {
        // Same row but skips an intervening box — detour above it.
        points = [
          start,
          { x: start.x, y: SKIP_DETOUR_Y },
          { x: end.x, y: SKIP_DETOUR_Y },
          end,
        ];
      }
    } else if (fromComp === "boost" || toComp === "boost") {
      const boostPt = fromComp === "boost" ? start : end;
      const espPt = fromComp === "esp32" ? start : end;
      points = [boostPt, { x: JOG_MID_X, y: boostPt.y }, { x: JOG_MID_X, y: espPt.y }, espPt];
    } else if (fromComp === "oled" || toComp === "oled") {
      const oledPt = fromComp === "oled" ? start : end;
      const espPt = fromComp === "esp32" ? start : end;
      const stubX = OLED_STUB_X_BASE + oledLane * OLED_STUB_X_STEP;
      const gapY = OLED_GAP_Y_BASE + oledLane * OLED_GAP_Y_STEP;
      oledLane += 1;
      points = [
        espPt,
        { x: stubX, y: espPt.y },
        { x: stubX, y: gapY },
        { x: oledPt.x, y: gapY },
        oledPt,
      ];
    } else {
      // Row box (bottom-edge pin) <-> ESP32: down to the shared channel,
      // across to the bus just left of the ESP32, then up/down into its pin.
      const rowPt = isRowBox(fromComp) ? start : end;
      const espPt = fromComp === "esp32" ? start : end;
      const laneY = CHANNEL_Y_BASE + channelLane * CHANNEL_LANE_STEP;
      const laneX = BUS_X_BASE - channelLane * BUS_LANE_STEP;
      channelLane += 1;
      points = [
        rowPt,
        { x: rowPt.x, y: laneY },
        { x: laneX, y: laneY },
        { x: laneX, y: espPt.y },
        espPt,
      ];
    }

    return [{ key: `${i}-${w.from}-${w.to}`, points, color, title }];
  });
}

function pointsToPath(points: Point[]): string {
  return points.map((p, i) => `${i === 0 ? "M" : "L"} ${p.x},${p.y}`).join(" ");
}

// shared/componentSpecs.json stores plain CSS color words (semantic labels,
// e.g. "black" for ground) — mapped here to values that stay legible in
// both themes. Raw "black"/"yellow" would be unreadable in dark mode /
// low-contrast in light mode respectively.
const WIRE_COLORS: Record<string, string> = {
  red: "#c0392b",
  black: "var(--text-primary)", // dark in light mode, white in dark mode
  orange: "#e08a1e",
  blue: "var(--accent)",
  yellow: "#c9a227",
};

/** Text with a surface-colored halo so labels stay legible over crossing wires. */
function HaloText({
  x, y, anchor, size, weight, color, children,
}: {
  x: number; y: number; anchor: "start" | "middle" | "end"; size: number;
  weight?: number; color: string; children: string;
}) {
  const shared = {
    x, y, textAnchor: anchor, fontSize: size, fontWeight: weight,
  } as const;
  return (
    <>
      <text {...shared} stroke="var(--surface-1)" strokeWidth={3} fill="none" strokeLinejoin="round">
        {children}
      </text>
      <text {...shared} fill={color}>
        {children}
      </text>
    </>
  );
}

interface ConnectionDiagramProps {
  profile: BuildProfile;
}

export function ConnectionDiagram({ profile }: ConnectionDiagramProps) {
  const components = getComponentsForProfile(profile);
  const wiring = getWiringForProfile(profile);
  const visibleBoxIds = new Set(components.map((c) => c.id));
  const activePinKeys = new Set(wiring.flatMap((w) => [w.from, w.to]));
  const routedWires = routeWires(wiring);

  return (
    <div className="rounded-xl p-4" style={{ background: "var(--surface-2)", border: "1px solid var(--border)" }}>
      <div className="mb-2 text-xs" style={{ color: "var(--text-muted)" }}>
        Scroll horizontally to see the full diagram →
      </div>
      <div className="overflow-x-auto">
        <svg viewBox="0 0 1180 480" width={1180} height={480} role="img" aria-label="Component wiring diagram">
        {routedWires.map((rw) => (
          <path
            key={rw.key}
            d={pointsToPath(rw.points)}
            fill="none"
            stroke={rw.color}
            strokeWidth={2.5}
            strokeLinecap="round"
            strokeLinejoin="round"
          >
            <title>{rw.title}</title>
          </path>
        ))}

        {Object.entries(BOXES)
          .filter(([id]) => visibleBoxIds.has(id))
          .map(([id, box]) => (
          <g key={id}>
            <rect
              x={box.x}
              y={box.y}
              width={box.w}
              height={box.h}
              rx={8}
              fill="var(--surface-1)"
              stroke="var(--text-muted)"
              strokeWidth={1.5}
            >
              <title>{components.find((c) => c.id === id)?.summary}</title>
            </rect>
            {box.label.split("\n").map((line, i) => (
              <HaloText
                key={i}
                x={box.x + box.w / 2}
                y={box.y + 18 + i * 14}
                anchor="middle"
                size={11}
                weight={i === 0 ? 600 : 400}
                color="var(--text-primary)"
              >
                {line}
              </HaloText>
            ))}

            {Object.entries(PINS[id] ?? {})
              .filter(([pinName]) => activePinKeys.has(`${id}.${pinName}`))
              .map(([pinName, pin]) => {
              const px = box.x + pin.dx;
              const py = box.y + pin.dy;
              const labelDx = pin.edge === "left" ? -7 : pin.edge === "right" ? 7 : 0;
              const labelDy = pin.edge === "bottom" ? 15 : pin.edge === "top" ? -9 : 3.5;
              const anchor = pin.edge === "left" ? "end" : pin.edge === "right" ? "start" : "middle";
              return (
                <g key={pinName}>
                  <circle cx={px} cy={py} r={3.5} fill="var(--accent)" stroke="var(--surface-1)" strokeWidth={1.5} />
                  <HaloText x={px + labelDx} y={py + labelDy} anchor={anchor} size={10} color="var(--text-muted)">
                    {pinName}
                  </HaloText>
                </g>
              );
            })}
          </g>
        ))}
        </svg>
      </div>

      <div className="mt-3 flex flex-wrap gap-x-4 gap-y-1 text-xs" style={{ color: "var(--text-muted)" }}>
        <LegendSwatch color={WIRE_COLORS.red} label="Power +" />
        <LegendSwatch color={WIRE_COLORS.black} label="Ground" />
        {profile === "current" && <LegendSwatch color={WIRE_COLORS.orange} label="3.3V" />}
        <LegendSwatch color={WIRE_COLORS.blue} label="I2C data / ADC signal" />
        <LegendSwatch color={WIRE_COLORS.yellow} label="I2C clock (optional OLED)" />
      </div>
    </div>
  );
}

function LegendSwatch({ color, label }: { color: string; label: string }) {
  return (
    <span className="inline-flex items-center gap-1.5">
      <span className="inline-block h-0.5 w-4" style={{ background: color }} />
      {label}
    </span>
  );
}
