# Enclosure Guide

`enclosure/battery_monitor.scad` is a parametric, two-part case: a base tray
(battery bay + electronics deck with mounting standoffs) and a screw-down
lid (OLED window + matching screw holes), joined with 4× M3 heat-set
inserts.

## Install OpenSCAD

Download from [openscad.org](https://openscad.org/) or, on Windows:

```bash
scoop install openscad
```

## Render and export

Open `enclosure/battery_monitor.scad` in the OpenSCAD GUI, or from the CLI:

```bash
cd enclosure
openscad -o base.stl -D 'part="base"' battery_monitor.scad
openscad -o lid.stl -D 'part="lid"' battery_monitor.scad
```

The `part` variable at the top of the file controls what's rendered:
`"base"`, `"lid"`, or `"both"` (side by side, for previewing — don't print
with `"both"` selected, export each part separately).

## Tuning before you print

**The default dimensions are starting points, not measured to real parts.**
Before printing, measure your actual ESP32 board, INA219/boost/TP4056
modules, and 18650 + holder, and adjust the parametric variables at the top
of the file:

| Variable | Default | What it controls |
|---|---|---|
| `board_width` / `board_length` | 28 / 55mm | ESP32 devkit footprint |
| `small_board_size` | 20mm | INA219 / TP4056 / boost converter footprint (shared, generously sized) |
| `battery_diameter` / `battery_length` | 19 / 67mm | 18650 cell + holder clearance |
| `oled_glass_width` / `oled_glass_height` | 24 / 12mm | Lid window cutout — match your OLED's actual visible glass |
| `wall_thickness` | 2mm | Outer wall thickness |
| `tolerance` | 0.2mm | General print-fit clearance |
| `usb_cutout_width` / `usb_cutout_height` | 10 / 6mm | USB port opening — check against your board's connector type (Micro-USB vs USB-C differ) |

The battery bay is deliberately just an **open rectangular compartment**
sized for the BOM's 18650 holder-with-leads — not a molded cylindrical
cradle. The holder is what actually retains the cell; the enclosure only
needs to fit its footprint. Secure the holder in the bay with double-sided
foam tape, or add your own mounting screws once you know its exact hole
spacing.

## Print settings

- **Material**: PETG recommended over PLA — better heat tolerance near the
  TP4056 charging IC.
- **Layer height**: 0.2mm is fine for this level of detail.
- **Orientation**: print the base tray open-side up (as modeled). Print the
  lid flat, text-side up if you keep the embossed label.
- The USB cutout is on a side wall — if your slicer flags it as an overhang,
  a couple of support touchpoints under that wall section are enough; no
  overhang exceeds ~45° elsewhere in the model.
- Both parts together use roughly 40–60g of filament and print in 3–5 hours
  combined on a typical 0.4mm nozzle FDM printer, depending on infill.

## Assembly hardware

4× M3 brass heat-set inserts pressed into the base tray's corner bosses
(soldering iron on a low-heat setting, press straight down, let cool before
handling), 4× M3×8 screws through the lid's clearance holes into them. See
[ASSEMBLY.md](ASSEMBLY.md) for the full build sequence.
