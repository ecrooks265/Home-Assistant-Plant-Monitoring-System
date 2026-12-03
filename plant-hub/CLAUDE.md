# CLAUDE.md — plant-hub (Raspberry Pi / Home Assistant)

Subscriber side. Home Assistant OS on a Raspberry Pi 4B, with the Mosquitto MQTT
broker add-on. The contract is `../contract/MQTT_CONTRACT.md`.

## Key fact: entities are NOT declared here

The ESP32 nodes self-register via MQTT discovery, so Home Assistant creates the sensor
entities automatically. This repo holds only **hub-side logic you write** — alerts and
the daily digest. Don't add manual `mqtt:` sensor definitions for these nodes; that
would duplicate the discovered entities.

## Contents

- `homeassistant/packages/plant_monitoring.yaml` — dry-plant alert + daily digest.
  Mirror of what lives in `/config/packages/` on the Pi.

## Entity IDs it depends on

With `NODE_SLUG = monstera`, discovery produces:
`sensor.monstera_moisture_pct`, `sensor.monstera_moisture_raw`,
`sensor.monstera_temperature`, `sensor.monstera_light_raw`, `sensor.monstera_rssi`.
Automations reference these exact IDs — they must match the firmware's `NODE_SLUG` and
entity keys. See `../contract/MQTT_CONTRACT.md` §7.

## Deploying changes to the Pi

HA config lives in `/config` on the Pi, not here. Get files across with the **Samba
share** or **Studio Code Server** add-on, then restart HA (Developer Tools → YAML →
Restart). Enable packages once in `configuration.yaml`:
```yaml
homeassistant:
  packages: !include_dir_named packages
```

## Placeholders to fill

- `notify.mobile_app_YOUR_PHONE` → the user's real notify service (HA companion app).
- Alert thresholds (currently 30% for 30 min) are starting guesses; tune per plant.

## Verifying end-to-end

Developer Tools → MQTT → Listen to `plants/#` shows raw node state arriving. Settings →
Devices & Services → MQTT lists each plant as a device once its node boots.
