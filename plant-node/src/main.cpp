// Plant node firmware — ESP32-C3 SuperMini
// Publishes sensor readings to MQTT and self-registers with Home Assistant
// via MQTT discovery. See contract/MQTT_CONTRACT.md for the topic/payload contract.
//
// Two power modes, selected in config.h:
//   * Always-on (default): USB powered. Stays connected and publishes every
//     PUBLISH_INTERVAL_MS, using an MQTT LWT for availability.
//   * Deep sleep (#define USE_DEEP_SLEEP): battery friendly. Wakes, reads,
//     publishes, then deep-sleeps SLEEP_SECONDS. Drops the LWT availability
//     topic and relies on expire_after instead (see contract/MQTT_CONTRACT.md section 4).

#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include "Adafruit_seesaw.h"
#include "config.h"
#include "plant_config.h"   // per-plant identity + calibration (see platformio.ini env)

// ---- Power-mode defaults (override in config.h) ----
#ifndef SLEEP_SECONDS
#define SLEEP_SECONDS 900           // seconds asleep between readings (15 min)
#endif
#ifndef WIFI_TIMEOUT_MS
#define WIFI_TIMEOUT_MS 20000UL     // give up on WiFi after this, then sleep
#endif
#ifndef MQTT_TRIES
#define MQTT_TRIES 3                // MQTT connect attempts per wake
#endif

WiFiClient    net;
PubSubClient  mqtt(net);
Adafruit_seesaw ss;

bool soilSensorPresent = false;
unsigned long lastPublish = 0;

// Topics (built once from NODE_ID)
const String baseTopic   = String("plants/") + NODE_ID;
const String stateTopic  = baseTopic + "/state";
const String statusTopic = baseTopic + "/status";

#ifdef USE_DEEP_SLEEP
#include "esp_sleep.h"
// expire_after must outlast a full nap or HA flaps the entities to
// "unavailable" between readings. Three naps + a margin is a safe default.
static const uint32_t SLEEP_EXPIRE_AFTER = (uint32_t)SLEEP_SECONDS * 3 + 120;
// Discovery configs are retained on the broker, so we only need to (re)publish
// them on a cold boot. This flag lives in RTC memory and survives deep sleep,
// but resets on power loss — exactly when we'd want to republish anyway.
RTC_DATA_ATTR bool discoveryPublished = false;
#endif

// ---- Helpers ----

float round1(float v) { return roundf(v * 10.0f) / 10.0f; }

int moistureToPct(uint16_t raw) {
  long pct = map((long)raw, CAL_DRY, CAL_WET, 0, 100);
  if (pct < 0)   pct = 0;
  if (pct > 100) pct = 100;
  return (int)pct;
}

// Publish one retained Home Assistant discovery config.
void publishSensorConfig(const char* key, const char* name,
                         const char* deviceClass, const char* unit,
                         const char* valueTemplate, bool diagnostic) {
  JsonDocument doc;
  doc["name"]           = name;
  doc["unique_id"]      = String(NODE_ID) + "_" + key;
  doc["object_id"]      = String(NODE_SLUG) + "_" + key;
  doc["state_topic"]    = stateTopic;
  doc["value_template"] = valueTemplate;
  doc["state_class"]    = "measurement";

#ifdef USE_DEEP_SLEEP
  // No availability_topic: a sleepy node disconnects every cycle, which would
  // flap an LWT to "offline". expire_after marks it unavailable only if a
  // reading is actually missed.
  doc["expire_after"]          = SLEEP_EXPIRE_AFTER;
#else
  doc["availability_topic"]    = statusTopic;
  doc["payload_available"]     = "online";
  doc["payload_not_available"] = "offline";
  doc["expire_after"]          = EXPIRE_AFTER_SECONDS;
#endif

  if (deviceClass) doc["device_class"]        = deviceClass;
  if (unit)        doc["unit_of_measurement"] = unit;
  if (diagnostic)  doc["entity_category"]     = "diagnostic";

  JsonObject device = doc["device"].to<JsonObject>();
  device["identifiers"].to<JsonArray>().add(NODE_ID);
  device["name"]         = NODE_NAME;
  device["model"]        = "ESP32-C3 Plant Node";
  device["manufacturer"] = "DIY";
  device["sw_version"]   = FW_VERSION;

  String topic = String("homeassistant/sensor/") + NODE_ID + "/" + key + "/config";
  char buf[1024];
  size_t n = serializeJson(doc, buf, sizeof(buf));
  mqtt.publish(topic.c_str(), (const uint8_t*)buf, n, true);  // retain=true
}

void publishDiscovery() {
  publishSensorConfig("moisture_pct", "Moisture",       "moisture",        "%",     "{{ value_json.moisture_pct }}", false);
  publishSensorConfig("moisture_raw", "Moisture (raw)", nullptr,           nullptr, "{{ value_json.moisture_raw }}", true);
  publishSensorConfig("temperature",  "Temperature",    "temperature",     "°C","{{ value_json.temperature }}", false);
  publishSensorConfig("light_raw",    "Light",          nullptr,           nullptr, "{{ value_json.light_raw }}",    false);
  publishSensorConfig("rssi",         "WiFi Signal",    "signal_strength", "dBm",   "{{ value_json.rssi }}",         true);
}

void publishState() {
  JsonDocument doc;
  doc["light_raw"] = analogRead(LDR_PIN);

  if (soilSensorPresent) {
    uint16_t m = ss.touchRead(0);
    doc["moisture_raw"] = m;
    doc["moisture_pct"] = moistureToPct(m);
    doc["temperature"]  = round1(ss.getTemp());
  } else {
    doc["moisture_raw"] = nullptr;   // serialized as JSON null
    doc["moisture_pct"] = nullptr;
    doc["temperature"]  = nullptr;
  }
  doc["rssi"] = WiFi.RSSI();

  char buf[256];
  size_t n = serializeJson(doc, buf, sizeof(buf));
  mqtt.publish(stateTopic.c_str(), (const uint8_t*)buf, n, false);
}

// Single WiFi attempt. timeoutMs == 0 means block until connected (always-on).
// Returns true once connected, false on timeout.
bool wifiConnect(uint32_t timeoutMs) {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("WiFi connecting");
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (timeoutMs && (millis() - start > timeoutMs)) {
      Serial.println(" timed out.");
      return false;
    }
    delay(250);
    Serial.print(".");
  }
  Serial.printf("\nWiFi up: %s\n", WiFi.localIP().toString().c_str());
  return true;
}

// Single MQTT connect attempt. Returns true if connected.
bool mqttConnectOnce() {
  String clientId = String("plant-node-") + NODE_ID;
#ifdef USE_DEEP_SLEEP
  return mqtt.connect(clientId.c_str(), MQTT_USER, MQTT_PASS);
#else
  // LWT: broker publishes "offline" (retained) if we vanish uncleanly.
  if (mqtt.connect(clientId.c_str(), MQTT_USER, MQTT_PASS,
                   statusTopic.c_str(), 0, true, "offline")) {
    mqtt.publish(statusTopic.c_str(), "online", true);  // retained
    return true;
  }
  return false;
#endif
}

#ifdef USE_DEEP_SLEEP
// ---- Deep-sleep path ----
void goToSleep() {
  Serial.printf("Sleeping %lus.\n", (unsigned long)SLEEP_SECONDS);
  Serial.flush();
  esp_sleep_enable_timer_wakeup((uint64_t)SLEEP_SECONDS * 1000000ULL);
  esp_deep_sleep_start();   // never returns; wake is a full reboot
}

void runCycleThenSleep() {
  // Bounded WiFi — if the AP is unreachable, don't sit awake draining the
  // battery; sleep and try again next cycle.
  if (!wifiConnect(WIFI_TIMEOUT_MS)) {
    goToSleep();
  }

  bool ok = false;
  for (int i = 0; i < MQTT_TRIES && !ok; i++) {
    ok = mqttConnectOnce();
    if (!ok) {
      Serial.printf("MQTT connect failed (rc=%d)\n", mqtt.state());
      delay(1000);
    }
  }
  if (!ok) {
    Serial.println("MQTT unreachable; sleeping.");
    goToSleep();
  }

  if (!discoveryPublished) {
    publishDiscovery();
    discoveryPublished = true;
  }
  publishState();

  // Let the publishes flush before we cut the radio.
  mqtt.loop();
  delay(150);
  mqtt.disconnect();
  WiFi.disconnect(true, true);

  goToSleep();
}
#endif

// ---- Arduino entry points ----

void setup() {
  Serial.begin(115200);
  delay(200);

  Wire.begin(I2C_SDA, I2C_SCL);       // remap off the GPIO8/9 defaults
  analogReadResolution(12);           // 0..4095

  soilSensorPresent = ss.begin(0x36);
  Serial.println(soilSensorPresent
    ? "Soil sensor found."
    : "Soil sensor not detected — running LDR only for now.");

  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setBufferSize(1024);           // discovery payloads exceed the 256B default!

#ifdef USE_DEEP_SLEEP
  runCycleThenSleep();                // reads, publishes, then deep-sleeps — never returns
#else
  while (!wifiConnect(0)) { }         // always-on: block until WiFi is up
#endif
}

void loop() {
#ifdef USE_DEEP_SLEEP
  // Unreachable: setup() sleeps before returning. Present so the sketch links.
#else
  if (WiFi.status() != WL_CONNECTED) { wifiConnect(0); }
  if (!mqtt.connected()) {
    while (!mqttConnectOnce()) {
      Serial.printf("MQTT connect failed (rc=%d), retrying...\n", mqtt.state());
      delay(2000);
    }
    publishDiscovery();
    Serial.println("MQTT connected; discovery published.");
  }
  mqtt.loop();

  if (millis() - lastPublish >= PUBLISH_INTERVAL_MS) {
    lastPublish = millis();
    publishState();
  }
#endif
}
