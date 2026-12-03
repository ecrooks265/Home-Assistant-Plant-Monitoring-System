#pragma once
// Copy this file to  include/config.h  and fill in your values.
// config.h holds SHARED secrets + pins + behaviour, and is gitignored.
//
// Per-plant identity + calibration are NOT here — they live in
// include/plants/<plant>.h (committed) and are chosen at build time by the
// PlatformIO environment (-D PLANT_*). See platformio.ini.

// ---- WiFi ----
#define WIFI_SSID   "your-ssid"
#define WIFI_PASS   "your-wifi-password"

// ---- MQTT broker (the Raspberry Pi / Home Assistant) ----
#define MQTT_HOST   "192.168.1.50"     // Pi's reserved IP, or "homeassistant.local"
#define MQTT_PORT   1883
#define MQTT_USER   "plantnode"        // a Home Assistant user the broker accepts
#define MQTT_PASS   "broker-password"

// ---- Firmware version (shared across nodes) ----
#define FW_VERSION  "0.1.0"

// ---- Pins (ESP32-C3 SuperMini) — shared across nodes ----
#define I2C_SDA     5                  // soil sensor SDA
#define I2C_SCL     6                  // soil sensor SCL
#define LDR_PIN     3                  // LDR divider -> ADC1 (works with WiFi on)

// ---- Behaviour (always-on mode; ignored under deep sleep) ----
#define PUBLISH_INTERVAL_MS    60000UL // publish every 60s
#define EXPIRE_AFTER_SECONDS   180     // HA marks entity unavailable after 180s silence
