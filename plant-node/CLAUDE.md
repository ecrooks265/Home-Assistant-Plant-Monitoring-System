# CLAUDE.md — plant-node (ESP32-C3 firmware)

Firmware for one plant sensor node. Publisher side of the system. The contract it must
satisfy is `../contract/MQTT_CONTRACT.md` — read it before changing topics or payloads.

## Build & flash

PlatformIO:
```
pio run                 # compile
pio run -t upload       # flash over USB-C
pio device monitor      # serial at 115200
```
Arduino IDE also works (see the note atop `platformio.ini`).

## Before building

`config.h` does not exist in the repo (gitignored). Create it:
```
cp include/config.example.h include/config.h
```
Then set WiFi, broker address, and this plant's `NODE_ID` / `NODE_SLUG` / `NODE_NAME`.
**Never commit `config.h`** — it holds credentials.

## Code shape

- `src/main.cpp` — connect WiFi → connect MQTT (with LWT) → publish retained HA
  discovery configs → publish combined-JSON state on an interval.
- Readings: LDR via `analogRead(GPIO3)`; soil via Adafruit seesaw over I2C (GPIO5/6).
- Soil sensor is **optional**: if `ss.begin()` fails, publish `null` for moisture/temp
  and keep running on the LDR.

## Invariants (don't break)

- `mqtt.setBufferSize(1024)` must stay — discovery payloads exceed PubSubClient's 256 B
  default and silently fail to publish otherwise.
- Pins: I2C SDA=5 / SCL=6, LDR=3. Not GPIO2/8/9 (strapping).
- Entity `<key>` names (`moisture_pct`, `moisture_raw`, `temperature`, `light_raw`,
  `rssi`) and `object_id` = `NODE_SLUG_<key>` must match the hub automations.

## Libraries

PubSubClient, ArduinoJson v7, Adafruit seesaw. ArduinoJson v7 API: `JsonDocument doc;`,
`doc["x"] = y;`, nested array via `.to<JsonArray>().add(...)`, `null` via
`doc["x"] = nullptr;`.
