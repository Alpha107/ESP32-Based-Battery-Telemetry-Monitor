# Battery Safety

This project can be built around a Li-ion cell or around AA/AAA cells
(NiMH, alkaline, or lithium primary) — see
[CONNECTIONS.md#multi-chemistry-battery-support](CONNECTIONS.md#multi-chemistry-battery-support).
The risk profile is very different between them. **Read the section for
whichever chemistry you're actually using** before you connect a real
battery — Li-ion below, AA/AAA further down.

## Li-ion (18650)

Li-ion batteries are safe when handled correctly and genuinely dangerous
when mishandled — damaged, counterfeit, or improperly protected cells can
vent, swell, or catch fire.

### Before you buy

- Buy 18650 cells from a **reputable seller** (Samsung, LG, Molicel, Sony/
  Murata are common legitimate brands). Counterfeit cells sold on marketplace
  sites with inflated capacity claims (e.g. "9900mAh" 18650s — physically
  impossible at that size) are a real and common fire risk.
- Always use a cell with, or paired with, a **protection circuit**. This
  project's TP4056 module (see [BOM.md](BOM.md)) provides over-charge,
  over-discharge, over-current, and short-circuit protection — don't skip it
  and wire a bare cell directly to the load.

### Handling

- Inspect the cell before every use: no dents, punctures, tears in the
  wrapper, or swelling. **Do not use a damaged or swollen cell** — dispose of
  it properly (see below).
- Never short the terminals — keep loose cells in a case or with the
  terminals covered, away from loose metal objects (keys, coins) in a bag or
  drawer.
- Never puncture, crush, or expose a cell to heat (including leaving it in a
  hot car).
- Double-check polarity before every connection. Reverse polarity into the
  protection circuit can destroy the protection IC, defeating the safety
  mechanism it's there to provide.

### Charging

- **Never charge unattended.** Charge on a fireproof, non-flammable surface
  (a ceramic tile, a metal tray) — not on a bed, carpet, or wooden desk —
  especially for the first several charge cycles of a new build.
- Charge within a reasonable temperature range (roughly 0–45°C /
  32–113°F). Avoid charging a cell that's cold from being outside, or one
  that's noticeably warm from recent heavy discharge.
- If a cell becomes hot, swollen, or starts smoking during charging,
  **do not touch it** — move it to a safe, non-flammable area if you can do
  so without risk, and let it fully discharge/cool in isolation. A swollen or
  vented cell should be disposed of, not reused.

### Disposal

Li-ion cells are recyclable and **should not go in household trash**. Most
hardware stores, electronics retailers, and municipal recycling programs
accept them (often free). Tape over the terminals before transporting a cell
for disposal or recycling.

### In this project specifically

- The TP4056 module's protection circuit is your primary safety net — verify
  it's genuinely present on whatever board you buy (cheap TP4056 boards
  without the DW01A + FS8205A protection pair exist and charge fine but
  provide no over-discharge/short-circuit protection).
- The firmware's coulomb-counting percentage estimate is for **informational
  display only** — it is not a safety cutoff. The physical protection circuit
  is what actually prevents over-charge/over-discharge; don't rely on the
  dashboard's percentage reading alone to decide when to stop charging or
  disconnect the load.

## AA/AAA (NiMH, Alkaline, Lithium Primary)

Meaningfully lower risk than Li-ion — no fire/explosion hazard from normal
misuse — but the rules differ by chemistry, and getting them backwards is
the main way to get hurt or ruin cells.

### ⚠ The one rule that matters most

**Know what's in the holder before you connect anything, and never attempt
to charge a chemistry that isn't designed for it:**

- **Alkaline — NEVER charge.** Attempting to recharge alkaline cells can
  cause them to vent, leak caustic electrolyte, or rupture. This project's
  AA/AAA builds have **no on-board charging circuit at all** specifically
  because of this — alkaline cells are used until depleted, then replaced.
- **Lithium Primary (e.g. Energizer Ultimate Lithium) — NEVER charge.**
  Same reasoning as alkaline; these are non-rechargeable by design.
- **NiMH — rechargeable, but not on this board.** The TP4056 is a Li-ion-
  specific CC-CV charger; using it on NiMH would overcharge and damage the
  cells (NiMH needs delta-V or timer-based charge termination, a different
  circuit entirely). Remove NiMH cells from the holder and charge them in a
  dedicated NiMH charger.
- **Never mix chemistries or cell ages in the same holder** (e.g. one fresh
  alkaline + one half-used alkaline, or NiMH + alkaline together) — mismatched
  cells in series can force a weaker cell into reverse charge as the others
  keep discharging, which can cause leakage even in "safe" chemistries.

### General handling

- Insert cells with correct polarity — the holder's markings are the
  reference, not the cells' printed labels alone.
- Don't short the terminals of loose cells (a 4-cell holder briefly outside
  the enclosure, e.g. during assembly, is the most common time this happens).
- Don't puncture or crush cells; don't expose them to heat.
- If a cell is leaking (visible residue, corrosion on the terminals), handle
  it with gloves and dispose of it — don't touch the residue directly.

### Disposal

NiMH and lithium primary cells are recyclable and shouldn't go in household
trash in most regions — check local rules. Alkaline is often accepted as
regular trash in some regions but is still commonly recyclable; when in
doubt, use a battery recycling drop-off (many hardware/electronics stores
offer one, often free).

### In this project specifically

- Because there's no on-board charging for any AA/AAA profile, the
  protection-circuit safety net that Li-ion relies on (TP4056) simply
  doesn't apply here — there's much less to go wrong, but also nothing
  actively protecting against a wiring mistake. Double-check polarity before
  first power-on regardless.
- See [CONNECTIONS.md#multi-chemistry-battery-support](CONNECTIONS.md#multi-chemistry-battery-support)
  for the boost-converter cell-count constraint (why every AA/AAA profile in
  this project uses 2 or 4 cells, never 1) and the voltage-divider resistor
  sizing note for multi-cell packs.
