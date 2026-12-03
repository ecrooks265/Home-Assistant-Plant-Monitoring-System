# Plant-node enclosure

A 3D-printable housing for one sensor node. Design goal in one line: **keep the
brain dry and above the soil, and let only the probe go down.**

## Design principles

- **Electronics stay above the pot.** The box sits on a stake above the soil line.
  Only the STEMMA soil-sensor cable runs down into the dirt; the C3, battery, and
  charger never touch wet soil.
- **The LDR must see light.** It sits behind a small window/hole, not sealed in
  opaque plastic, or light readings die.
- **Vent, don't seal.** A hermetic box traps condensation against the board. Indoor
  plants' real threat is watering splash, so shield from above/sides but leave small
  vents. (Add conformal coating or clear nail polish on the board for cheap humidity
  resistance.)
- **Keep the antenna corner clear and dry** — the C3's PCB antenna end shouldn't be
  wrapped in damp material or anything metallic, or WiFi range suffers.
- **Everything serviceable.** USB-C reachable for charging/flashing, lid removable to
  swap the AA cells.

## Features in the model

- Raised box on a tapered **stake** (spike) that pushes into the soil.
- **Cable channel** down the centre of the stake for the soil-sensor lead (so the
  cable is protected and the sensor exits at the bottom).
- **LDR window** on the front, up high (away from splashes).
- **USB-C access slot** on one side.
- **Vent slots** on the back, shielded by the box overhang.
- **Plug lid** that drops into the cavity (print separately).

## Print notes

- **Material:** PETG or ASA, not PLA. PLA softens in a warm sunny window and is more
  brittle; PETG/ASA handle heat and humidity far better.
- **Walls:** 2.4 mm (6 perimeters at a 0.4 mm nozzle) for rigidity on the stake.
- **Orientation:** print the body stake-down or on its back; the lid flat, lip up.
  Aim for no supports by keeping the USB slot and vents as simple through-cuts.
- **Fit:** the lid uses a 0.3 mm gap per side — tune to your printer's tolerance.

## IMPORTANT: this is a starting scaffold

`plant_node_stake.scad` is parametric but built on **estimated dimensions**. Before
printing, measure your real parts — the 4x AA holder, the assembled board, your USB-C port, and the soil-sensor cable/connector you're waiting on — and
update the variables at the top marked `TODO`. Print a quick corner/lid test before
committing to the full enclosure. Treat the first print as a fit check, not the final.

## Workflow

1. Open `plant_node_stake.scad` in OpenSCAD.
2. Edit the parameters to your measured dimensions.
3. Preview (F5), then render (F6), then Export as STL.
4. Slice and print body + lid; test fit; iterate.
