// Parametric plant-node enclosure (stake style) — STARTING SCAFFOLD.
// Measure your real parts and update every value marked TODO before printing.
// Units: millimetres. In OpenSCAD: F5 preview, F6 render, then export STL.

/* ---------------- Parameters (measure & adjust) ---------------- */
wall          = 2.4;   // wall thickness (2.4 = 6 perimeters @ 0.4mm nozzle)

// Internal cavity must fit the 4x AA holder + the board.
// Placeholder sized for a 2x2 AA holder (~58 x 31 x 16) plus board + clearance.
cavity_w      = 64;    // TODO MEASURE your 4x AA holder, then add the board + clearance
cavity_d      = 36;    // TODO
cavity_h      = 24;    // TODO

lid_gap       = 0.3;   // clearance per side for the plug lid (printer-dependent)
lid_lip       = 5;     // how deep the lid plugs into the cavity

usb_w         = 12;    // TODO USB-C access slot width
usb_h         = 7;     // TODO USB-C access slot height
usb_z         = 6;     // height of USB slot bottom above the box floor

ldr_window_d  = 6;     // LDR light-window diameter
cable_d       = 7;     // TODO soil-sensor cable pass-through diameter

stake_len     = 60;    // spike length below the box
stake_w       = 16;    // spike base width
tip_d         = 3;     // spike tip diameter

show_lid      = true;  // also render the lid off to the side

$fn = 48;

/* ---------------- Derived ---------------- */
box_w = cavity_w + 2*wall;
box_d = cavity_d + 2*wall;
box_h = cavity_h + wall;   // floor only; open top closed by the lid

/* ---------------- Modules ---------------- */
module box_body() {
  difference() {
    cube([box_w, box_d, box_h]);                 // outer shell

    translate([wall, wall, wall])                // hollow cavity (open top)
      cube([cavity_w, cavity_d, cavity_h + 1]);

    // USB-C slot, left side (x = 0 face)
    translate([-1, box_d/2 - usb_w/2, wall + usb_z])
      cube([wall + 2, usb_w, usb_h]);

    // LDR window, front (y = 0 face), high up
    translate([box_w/2, -1, box_h - 7])
      rotate([-90, 0, 0]) cylinder(h = wall + 2, d = ldr_window_d);

    // Vent slots, back (y = box_d face), shielded by the overhang
    for (z = [10 : 6 : box_h - 8])
      translate([box_w/2 - 7, box_d - wall - 1, z])
        cube([14, wall + 2, 2]);
  }
}

module stake() {
  difference() {
    hull() {                                     // tapered spike under the box
      translate([box_w/2 - stake_w/2, box_d/2 - stake_w/2, 0])
        cube([stake_w, stake_w, 1]);
      translate([box_w/2, box_d/2, -stake_len])
        cylinder(h = 1, d = tip_d);
    }
    // cable channel up through the stake and the box floor
    translate([box_w/2, box_d/2, -stake_len])
      cylinder(h = stake_len + wall + 2, d = cable_d);
  }
}

module lid() {
  union() {
    cube([box_w, box_d, wall]);                  // cap plate
    translate([wall + lid_gap, wall + lid_gap, -lid_lip])
      cube([cavity_w - 2*lid_gap, cavity_d - 2*lid_gap, lid_lip + 0.01]);
  }
}

/* ---------------- Assembly ---------------- */
box_body();
stake();

if (show_lid)
  translate([box_w + 15, 0, lid_lip])            // lid printed separately
    lid();
