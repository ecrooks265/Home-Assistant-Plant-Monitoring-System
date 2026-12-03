#pragma once
// Boston Fern — node identity + calibration. Non-secret; safe to commit.
// Selected at build time by `-D PLANT_BOSTON_FERN` (see platformio.ini).

#define NODE_ID     "plant-boston-fern"    // MQTT topics + HA device id
#define NODE_SLUG   "boston_fern"          // entity_id prefix -> sensor.boston_fern_*
#define NODE_NAME   "Boston Fern"          // friendly name in Home Assistant

// Calibration for THIS board's sensor.
// TODO: measure this sensor (raw in dry air, raw in saturated soil) and set these.
#define CAL_DRY     350
#define CAL_WET     1015

// Power: battery deep sleep.
#define USE_DEEP_SLEEP
#define SLEEP_SECONDS   900                // 15 min between readings
