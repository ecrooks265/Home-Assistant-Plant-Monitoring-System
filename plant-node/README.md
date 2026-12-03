# plant-node

ESP32-C3 SuperMini firmware for a plant sensor node. Reads soil moisture
(Adafruit STEMMA, I2C) and light (LDR), publishes to MQTT, and self-registers with
Home Assistant via MQTT discovery.

One half of the system — the hub lives in **`plant-hub`**, and the shared
topic/payload contract is in **`../contract/MQTT_CONTRACT.md`**.

## Config layout

One firmware, many plants. Shared settings live in one gitignored file; each plant's
identity is a small committed file, picked at build time by a PlatformIO environment.

- `include/config.h` — **shared** secrets + pins + behaviour (WiFi, broker, pins).
  Gitignored. Copy from `config.example.h` and fill in once.
- `include/plants/<plant>.h` — **per-plant** identity + calibration (`NODE_ID`/`SLUG`/
  `NAME`, `CAL_DRY`/`CAL_WET`, deep-sleep). Committed, so each node's config is saved.
- `include/plant_config.h` — selects the plant header from the build's `-D PLANT_*`.
- `platformio.ini` — one `[env:<plant>]` per plant, each setting its `-D PLANT_*`.

## Setup

1. Create the shared config and fill in WiFi + broker (once):
   ```
   cp include/config.example.h include/config.h
   ```
2. Build & flash the environment for the plant/board you're flashing:
   ```
   pio run -e philodendron -t upload
   pio device monitor -e philodendron
   ```
   (Or pick the environment in the PlatformIO toolbar, then Upload/Monitor.)
3. The device appears in Home Assistant automatically via MQTT discovery.

## Adding a plant

1. Copy an existing header to `include/plants/<newplant>.h`; set its `NODE_ID` /
   `NODE_SLUG` / `NODE_NAME`, and calibrate `CAL_DRY`/`CAL_WET` for that board's sensor.
2. Add the `#elif defined(PLANT_<NEWPLANT>)` branch in `include/plant_config.h`.
3. Add an `[env:<newplant>]` block in `platformio.ini` with `-D PLANT_<NEWPLANT>`.
4. Flash that environment, and add a matching alert in `plant-hub`'s
   `plant_monitoring.yaml`.

## Notes

- **Libraries:** PubSubClient, ArduinoJson (v7), Adafruit seesaw — pulled by `platformio.ini`.
- **PubSubClient buffer:** discovery payloads exceed the 256-byte default, so the
  firmware calls `setBufferSize(1024)`. Keep it.
- **C3 USB:** build flags set `ARDUINO_USB_MODE=1` + `ARDUINO_USB_CDC_ON_BOOT=1`
  (hardware USB-Serial/JTAG). Without both, the build fails to find `USBSerial`.
- **Reflashing under deep sleep:** the USB port only appears briefly each wake —
  hold **BOOT**, tap **RST**, release **BOOT** to force the bootloader for uploads.
- **Soil sensor optional:** no STEMMA cable → LDR only, `null` moisture/temp until plugged.
- **Calibration is per sensor:** set `CAL_DRY`/`CAL_WET` in that plant's header, not globally.
- **Power / battery:** deep sleep is enabled per-plant (`USE_DEEP_SLEEP`). See
  `docs/power-and-deep-sleep.md` and `../contract/MQTT_CONTRACT.md` §4.
