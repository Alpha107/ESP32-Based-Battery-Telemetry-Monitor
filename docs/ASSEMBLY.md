# Assembly Procedure

Read [SAFETY.md](SAFETY.md) before starting — this build involves a Li-ion
cell. Parts referenced below are from [BOM.md](BOM.md); wiring is fully
detailed in [WIRING.md](WIRING.md) and [CONNECTIONS.md](CONNECTIONS.md).

## 1. Prep the battery and protection board

1. Inspect the 18650 cell for damage (dents, swelling, torn wrap) — don't
   use a damaged cell.
2. Solder or clip short leads from the TP4056 module's `BAT+`/`BAT-` pads to
   the battery holder's leads. **Check polarity twice** before connecting the
   cell — reverse polarity can destroy the protection IC.
3. With the cell inserted, measure `OUT+`/`OUT-` on the TP4056 with a
   multimeter. You should read the cell's resting voltage (~3.6–3.9V for a
   partially charged cell).

## 2. Breadboard prototype

1. Wire the INA219, boost converter, and ESP32 on the breadboard per
   [WIRING.md](WIRING.md), leaving the battery disconnected for now.
2. Power the ESP32 from USB (not the battery yet) and confirm it boots
   (onboard LED behavior, or `pio device monitor` showing boot logs — see
   [FIRMWARE.md](FIRMWARE.md)).
3. Connect the battery. Measure voltage at the INA219's `VIN+`/`VIN-` pins to
   confirm the current-sense wiring is in the right orientation (`VIN+`
   toward the battery, `VIN-` toward the load — see the polarity warning in
   [WIRING.md](WIRING.md)).
4. Flash the firmware (see [FIRMWARE.md](FIRMWARE.md)) and open the
   dashboard at the device's IP. Confirm live voltage/current readings look
   sane before moving on.

## 3. Solder to perfboard

Breadboard jumper contacts aren't reliable enough for a portable, enclosed
device — move the working circuit to soldered perfboard once you've
validated it on the breadboard.

1. Lay out the perfboard to roughly match the enclosure's electronics-deck
   footprint (see [ENCLOSURE.md](ENCLOSURE.md)) — ESP32 on one side, INA219 +
   boost converter clustered near it.
2. Solder point-to-point per the wiring table, double-checking each
   connection against [WIRING.md](WIRING.md) as you go.
3. Re-run the same voltage/current sanity checks from step 2 before
   buttoning things up.

## 4. Mount in the enclosure

1. Print `enclosure/battery_monitor.scad` (see [ENCLOSURE.md](ENCLOSURE.md)
   for tuning the parametric dimensions against your actual parts first).
2. Install the M3 heat-set inserts into the base tray's corner bosses with a
   soldering iron on a low-heat setting.
3. Mount the perfboard assembly on its standoffs, seat the battery holder in
   the battery bay, and route wires through the divider-wall slot.
4. If using the OLED, position it behind the lid's window cutout.
5. Screw the lid down.

## 5. First power-on checklist

- [ ] Multimeter check: battery voltage present at TP4056 `OUT+`, correct
      polarity, no shorts to ground.
- [ ] Boost converter output trimmed to 5.0V *before* it was ever connected
      to the ESP32.
- [ ] ESP32 boots and opens the `BatteryMonitor-Setup` WiFi AP (first boot)
      or connects to your saved network.
- [ ] Dashboard reachable at `http://batterymonitor.local` (or the device's
      IP), showing live, plausible voltage/current/percentage.
- [ ] Switch the dashboard to Live mode and confirm it matches Demo mode's
      layout — same gauge, same stat tiles, same chart.
- [ ] Let it run for a few minutes on battery power and confirm the percent
      estimate decreases at a plausible rate under load.

You're done. See [DASHBOARD.md](DASHBOARD.md) for day-to-day use and
[FIRMWARE.md](FIRMWARE.md) for reflashing/troubleshooting.
