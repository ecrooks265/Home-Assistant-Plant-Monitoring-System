# Plant Care System (ESP32-C3 SuperMini)

Taking care of plants involves a lot of small, easy-to-forget tasks. It's hard to track what each plant needs day-to-day, and as someone without the blessing of a green thumb (I kill every plant I own), I wanted an easy way to care for plants without wasting time obsessing over manual tracking.

This project is a **networked system of plant monitors**: small, cheap sensor nodes — one per plant — that measure soil moisture and light, report to a central hub, and tell me when a plant actually needs attention. Future plans include soil pH. Over time I want to reduce each node to the minimum components needed, to lower the per-node cost and make the system scalable. The ESP32-C3 SuperMini is just the starting point because I had one lying around.

## How it works

Each node is a small, low-power microcontroller that wakes on a schedule, takes readings, and relays them to a **main hub application** running on a persistent computer (a desktop or a Raspberry Pi). The hub is where I make daily checks to decide what needs care.

```
[ Plant node 1 ]  ─┐
[ Plant node 2 ]  ─┼──►  Hub (Raspberry Pi / desktop)  ──►  Alerts + dashboard
[ Plant node N ]  ─┘         (collects readings, flags plants needing care)
```

- **One node per plant**, each with a soil moisture sensor and a light sensor.
- On a timed schedule, a node reads its sensors and compares them against **per-plant thresholds** (manually configured expected moisture/light ranges based on the plant species).
- Readings go to the hub, which surfaces anything out of range — e.g. a plant that needs watering or soil that's due for a change.
- Scheduling of routine maintenance (soil changes, trimming, height measurement, repotting, etc.) lives in the hub app. That's a **separate project**: _[link TBD]_.

## Repository layout

A single repository with three parts, joined only by the versioned MQTT contract:

- **`plant-node/`** — ESP32-C3 firmware (the publisher). PlatformIO, one build
  environment per plant (`include/plants/<plant>.h`).
- **`plant-hub/`** — Home Assistant config (the subscriber, and the base of the
  wider home-network setup). MQTT discovery auto-creates the sensor entities.
- **`contract/`** — the interface both sides agree on: `MQTT_CONTRACT.md` plus a
  machine-readable `state.schema.json`. Versioned (currently **v1.0.0**).
- **`plant-node/enclosure/`** — 3D-printable housing (OpenSCAD + notes).

**Home Assistant is the hub of record** — alerts, the daily digest, and any future
home-automation integrations live there. A node only has to speak the contract, so
new node types (other MCUs, extra sensors) or additional hubs slot in without
touching the rest.

## Architecture notes

- **Transport:** planning to use **MQTT** — it's the standard pattern for many small sensors reporting to one hub, and pairs naturally with a Raspberry Pi running a broker (e.g. Mosquitto). _[decision not final]_
- **Node lifecycle (battery nodes):** `deep sleep → wake → read → publish → sleep`. The C3 draws ~5 µA in deep sleep, which is the difference between a node lasting days vs. months on a battery.
- **Mains-powered nodes:** if a node is USB-powered, deep sleep matters less and it can just report on a timer.

## Hardware

### Bill of materials (per node)

| Component | Part | Notes | Approx. cost |
|---|---|---|---|
| Microcontroller | ESP32-C3 SuperMini | WiFi + BLE, USB-C | _TBD_ |
| Soil moisture sensor | Adafruit STEMMA Soil Sensor | I2C, capacitive (won't corrode), bonus temp reading | ~$7.50 |
| Light sensor | LDR (photoresistor) | analog, needs a fixed resistor for the divider | _TBD_ |
| Divider resistor | ~10 kΩ | pairs with the LDR | _TBD_ |
| Decoupling cap (optional) | 10 µF electrolytic, radial | smooths power / filters ADC noise; **not required for a first prototype** | _TBD_ |

> Note: the 10 µF electrolytic capacitors are **polarized** — longer leg positive, stripe marks negative — so orientation matters. They're a noise-filtering nice-to-have, not essential to get readings.

### Pin plan (ESP32-C3 SuperMini)

Two traps on this board drove these choices:

1. **Don't use the default I2C pins.** Arduino defaults I2C to GPIO8/GPIO9 on generic C3 boards, but on the SuperMini GPIO8 drives the onboard LED and GPIO9 is the BOOT button — and both are strapping pins. Remap I2C to free pins with `Wire.begin(SDA, SCL)`.
2. **The LDR must be on ADC1.** ADC2 (GPIO5) stops working when WiFi is enabled, and this project uses WiFi. ADC1 is GPIO0–GPIO4 — so the light sensor goes there (avoiding GPIO2, a strapping pin).

| Function | Pin | Why |
|---|---|---|
| Soil sensor SDA | GPIO5 | free once WiFi claims ADC2 anyway |
| Soil sensor SCL | GPIO6 | general-purpose, no boot role |
| LDR (analog in) | GPIO3 | ADC1 — works with WiFi on |
| Soil sensor VIN | 3V3 | — |
| Soil sensor GND | GND | — |

**Avoid for anything driven at boot:** GPIO2, GPIO8, GPIO9 (strapping pins).

> Pin labels vary slightly by manufacturer — verify against your board's silkscreen. The GPIO2/8/9 strapping rule holds for every ESP32-C3.

### LDR wiring (voltage divider)

```
3.3V ── LDR ──┬── 10kΩ ── GND
              │
           GPIO3 (ADC1)
```

If you add a smoothing cap: positive leg on the GPIO3 junction, negative to GND.

## Software

- **Framework:** Arduino (Arduino-ESP32 core) to start; may move to PlatformIO later.
- **Library:** [Adafruit seesaw](https://github.com/adafruit/Adafruit_Seesaw) for the soil sensor (install via Arduino Library Manager). The LDR uses the built-in `analogRead`.
- **Calibration:** the soil moisture value is relative, not a percentage. Record the reading in dry air and in a cup of water to establish your 0% / 100% endpoints; do the same for the LDR (dark vs. lit).

## Roadmap

- [ ] **v0.1** — single node, serial output only (moisture + temp + light)
- [ ] **v0.2** — WiFi + MQTT publish to a local broker
- [ ] **v0.3** — hub integration (collect, store, alert on out-of-range readings)
- [ ] **v0.4** — deep sleep + battery operation
- [ ] **v0.5** — per-plant threshold config
- [ ] **Future** — soil pH sensing; reduce node to minimum-cost component set

## Docs and resources

- **ESP32-C3 datasheet:** https://www.espressif.com/documentation/esp32-c3_datasheet_en.pdf
- **Arduino-ESP32 docs (ADC, I2C):** https://docs.espressif.com/projects/arduino-esp32/en/latest/
- **STEMMA Soil Sensor guide:** https://learn.adafruit.com/adafruit-stemma-soil-sensor-i2c-capacitive-moisture-sensor
- **Adafruit seesaw library:** https://github.com/adafruit/Adafruit_Seesaw
- **I2C primer:** https://learn.adafruit.com/i2c
- **Voltage dividers:** https://learn.sparkfun.com/tutorials/voltage-dividers
