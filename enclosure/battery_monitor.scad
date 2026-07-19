// Battery Percentage Monitor — parametric enclosure
// Two-part case: a base tray (battery bay + board standoffs) and a
// screw-down lid (OLED window + matching screw holes), joined with 4x M3
// heat-set inserts. See docs/ENCLOSURE.md for print settings and the
// tuning workflow once you have real parts to measure.
//
// Render: OpenSCAD -> F6 (render) -> Export as STL.
// Toggle `part` below to export the base and lid separately, or leave as
// "both" to preview them side by side.

part = "both"; // "base" | "lid" | "both"

/* ---------------- Board & battery dimensions (mm) ---------------- */
// Starting points based on a standard ESP32-WROOM-32 devkit and a bare
// 18650 cell — re-measure your actual parts and adjust before printing.
board_width      = 28;   // ESP32 devkit width
board_length     = 55;   // ESP32 devkit length
small_board_size = 20;   // INA219 / TP4056 / boost converter footprint (square-ish, roomy)
battery_diameter = 19;   // 18650 cell (18mm) + clearance
battery_length   = 67;   // 18650 cell (65mm) + clearance
oled_width       = 27;   // 0.96" SSD1306 module PCB width
oled_height      = 18;   // 0.96" SSD1306 module PCB height
oled_glass_width = 24;   // visible glass cutout
oled_glass_height = 12;

/* ---------------- Shell ---------------- */
wall_thickness  = 2;
floor_thickness = 2;
lid_thickness   = 2;
tolerance       = 0.2;
case_height     = 24; // interior clear height above the floor

/* ---------------- Mounting ---------------- */
standoff_diameter = 6;
standoff_height   = 4;       // board sits this high off the floor
insert_diameter   = 4.0;     // M3 brass heat-set insert OD — verify against your insert's datasheet
insert_depth      = 5;
screw_clear_diameter = 3.4;  // clearance hole through the lid for an M3 screw

/* ---------------- Cutouts ---------------- */
usb_cutout_width  = 10;
usb_cutout_height = 6;
vent_slot_width   = 2;
vent_slot_length  = 14;
vent_slot_count   = 5;
vent_slot_gap     = 4;

$fn = 48;

/* ---------------- Derived layout ----------------
   Interior is split lengthwise into a battery bay (a horizontal cylindrical
   cavity) and an electronics deck (flat floor with standoffs). */
battery_bay_width = battery_diameter + 2 * tolerance + 4;
electronics_width = board_width + small_board_size + 14;
divider_wall      = wall_thickness;

interior_width  = battery_bay_width + divider_wall + electronics_width;
interior_length = max(board_length + small_board_size + 12, battery_length + 4);

case_width  = interior_width + wall_thickness * 2;
case_length = interior_length + wall_thickness * 2;
case_outer_height = floor_thickness + case_height;

corner_inset = 7;

function corner_positions() = [
  [corner_inset, corner_inset],
  [case_width - corner_inset, corner_inset],
  [corner_inset, case_length - corner_inset],
  [case_width - corner_inset, case_length - corner_inset],
];

module screw_boss(h, with_insert = true) {
  difference() {
    cylinder(d = standoff_diameter * 1.7, h = h);
    if (with_insert)
      translate([0, 0, h - insert_depth])
        cylinder(d = insert_diameter, h = insert_depth + 0.5);
  }
}

module board_standoffs(origin, w, l, h = standoff_height) {
  margin = 4;
  positions = [
    [origin[0] + margin, origin[1] + margin],
    [origin[0] + w - margin, origin[1] + margin],
    [origin[0] + margin, origin[1] + l - margin],
    [origin[0] + w - margin, origin[1] + l - margin],
  ];
  for (p = positions)
    translate([p[0], p[1], floor_thickness])
      cylinder(d = standoff_diameter, h = h);
}

module vent_slots(origin) {
  for (i = [0 : vent_slot_count - 1])
    translate([origin[0] + i * (vent_slot_width + vent_slot_gap), origin[1], -0.5])
      cube([vent_slot_width, vent_slot_length, floor_thickness + 1]);
}

module base_tray() {
  battery_origin     = [wall_thickness, wall_thickness];
  electronics_origin = [wall_thickness + battery_bay_width + divider_wall, wall_thickness];

  difference() {
    cube([case_width, case_length, case_outer_height]);

    // Battery bay: an open rectangular compartment, not a molded cylindrical
    // cradle — the BOM's 18650 holder (with leads) is what actually retains
    // the cell, so this bay only needs to fit the holder's footprint. Left
    // as a plain open bay (secure the holder with double-sided foam tape or
    // its own mounting screws once you have the real part to measure).
    translate([battery_origin[0], battery_origin[1], floor_thickness])
      cube([battery_bay_width, interior_length, case_height + 1]);

    // electronics deck cavity — kept separate from the battery bay by a
    // solid `divider_wall`-thick strip between the two cuts below.
    translate([electronics_origin[0], electronics_origin[1], floor_thickness])
      cube([electronics_width, interior_length, case_height + 1]);

    // battery lead/wire slot through the divider wall
    translate([
      battery_origin[0] + battery_bay_width - 2,
      battery_origin[1] + battery_length / 2 - 4,
      floor_thickness + 2,
    ])
      cube([divider_wall + 4, 8, 6]);

    // USB cutout on the front wall, aligned to where the ESP32 sits
    translate([-1, electronics_origin[1] + 10, floor_thickness + 6])
      cube([wall_thickness + 2, usb_cutout_width, usb_cutout_height]);

    // ventilation over the TP4056/boost area (second small-board slot)
    vent_slots([electronics_origin[0] + board_width + 4, electronics_origin[1] + small_board_size + 6]);
  }

  // corner screw bosses (through to the lid)
  for (p = corner_positions())
    translate([p[0], p[1], floor_thickness])
      screw_boss(standoff_height + 6);

  // ESP32 standoffs
  board_standoffs(electronics_origin, board_width, board_length);

  // two small-board standoff clusters (INA219 + boost, TP4056) beside the ESP32
  board_standoffs(
    [electronics_origin[0] + board_width + 4, electronics_origin[1]],
    small_board_size, small_board_size
  );
  board_standoffs(
    [electronics_origin[0] + board_width + 4, electronics_origin[1] + small_board_size + 6],
    small_board_size, small_board_size
  );
}

module lid() {
  difference() {
    cube([case_width, case_length, lid_thickness]);

    for (p = corner_positions())
      translate([p[0], p[1], -0.5])
        cylinder(d = screw_clear_diameter, h = lid_thickness + 1);

    // OLED window, centered over the electronics deck's first small-board slot
    translate([
      wall_thickness + battery_bay_width + divider_wall + (board_width + small_board_size + 14) / 2,
      wall_thickness + interior_length - oled_height,
      -0.5,
    ])
      cube([oled_glass_width, oled_glass_height, lid_thickness + 1], center = false);
  }

  // embossed label — purely cosmetic, safe to remove if your slicer/font setup complains
  translate([case_width / 2, 10, lid_thickness])
    linear_extrude(height = 0.6)
      text("BATTERY DASHBOARD", size = 4, halign = "center", valign = "center");
}

if (part == "base") {
  base_tray();
} else if (part == "lid") {
  lid();
} else {
  base_tray();
  translate([0, case_length + 10, 0]) lid();
}
