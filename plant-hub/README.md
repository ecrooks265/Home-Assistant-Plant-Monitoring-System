# plant-hub

The Raspberry Pi side of the plant monitoring system. Runs Home Assistant OS (HAOS),
which receives readings over MQTT and surfaces them as a dashboard, alerts, and a
daily digest.

Because the ESP32 nodes self-register via MQTT discovery, this repo holds **only the
hub-side logic you write** — not the sensor entities (those appear automatically).
The shared contract is in **`../contract/MQTT_CONTRACT.md`**.

## What runs where

- **HAOS** is installed on the Pi (via Raspberry Pi Imager → *Other specific-purpose
  OS* → Home Assistant). HAOS manages its own OS, WiFi, and users — you don't set
  those in the Imager.
- **Mosquitto broker** is installed from the HA Add-on Store (search *MQTT*). The
  nodes connect to it on port **1883**.
- HA's own config lives in `/config` on the Pi. This repo mirrors the parts worth
  version-controlling.

## Contents

```
homeassistant/
  packages/
    plant_monitoring.yaml   # dry-plant alerts + daily digest
```

## Installing the package

1. Get this file onto the Pi's `/config/packages/` directory. Easiest options: the
   **Samba share** or **Studio Code Server** add-on from the HA Add-on Store, which
   let you edit `/config` from your laptop.
2. Enable packages once in `/config/configuration.yaml`:
   ```yaml
   homeassistant:
     packages: !include_dir_named packages
   ```
3. In `plant_monitoring.yaml`, replace `notify.mobile_app_YOUR_PHONE` with your real
   notify service (install the HA companion app on your phone to create one).
4. Restart Home Assistant (Developer Tools → YAML → Restart).

## Verifying a node is reporting

- **Settings → Devices & Services → MQTT** should list each plant as a device once its
  node boots.
- **Developer Tools → MQTT → Listen to topic** `plants/#` shows the raw state messages
  arriving — useful for confirming the contract end-to-end.

## Keeping the Pi reliable (worth doing before you depend on it)

- Prefer booting HAOS from a USB SSD over an SD card for a 24/7 logger.
- Give the Pi a **DHCP reservation** in your router so its IP doesn't move — the nodes
  point at that address.
