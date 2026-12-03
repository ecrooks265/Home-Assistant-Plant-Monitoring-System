# CLAUDE.md — Plant Monitoring System

Context for Claude when working in this workspace. Read this and `contract/MQTT_CONTRACT.md`
before changing either subproject.

## What this is

A networked plant-monitoring system: small ESP32-C3 sensor nodes (one per plant)
report soil moisture and light over MQTT to a Raspberry Pi running Home Assistant,
which stores readings and surfaces alerts + a daily digest.

## Layout

- `contract/MQTT_CONTRACT.md` — **the source of truth.** The topic structure and discovery
  payloads that both subprojects must agree on. Change it here first, then update
  both sides.
- `plant-node/` — ESP32-C3 SuperMini firmware (publisher). PlatformIO, also
  Arduino-IDE compatible.
- `plant-hub/` — Raspberry Pi / Home Assistant config (subscriber). HAOS + Mosquitto.
- `README.md` — project overview, hardware, pin plan, roadmap.

## The golden rule

The two codebases are joined only by the MQTT contract. The firmware's entity `<key>`
names and `NODE_SLUG` determine the Home Assistant `entity_id`s that the hub's
automations reference. **If you rename a key, a slug, or a topic, update all three:
`contract/MQTT_CONTRACT.md`, the firmware, and the hub package.** They drift silently otherwise.

## Hardware facts that bite (don't rediscover these)

- Board: **ESP32-C3 SuperMini**. I2C is remapped off the GPIO8/9 defaults (those are
  the onboard LED and BOOT button, both strapping pins). Using them breaks uploads.
- Pin plan: soil sensor I2C on SDA=GPIO5 / SCL=GPIO6; LDR on GPIO3 (ADC1 — ADC2/GPIO5
  dies when WiFi is on). Avoid GPIO2/8/9 for anything driven at boot.
- PubSubClient's default buffer is 256 B — too small for HA discovery payloads. The
  firmware calls `setBufferSize(1024)`; keep it.

## Current stage

Proof of concept, always-on (USB powered). The STEMMA soil sensor cable may not be
connected yet — the firmware treats the soil sensor as optional and publishes `null`
for moisture/temp until it's present. Battery/deep-sleep is a later milestone (notes
in `contract/MQTT_CONTRACT.md` §4 and the bottom of `plant-node/src/main.cpp`).

## Things left as placeholders (don't invent values)

- `CAL_DRY` / `CAL_WET` in node config — must be measured from the real sensor.
- `notify.mobile_app_YOUR_PHONE` in the hub package — the user's real notify service.
