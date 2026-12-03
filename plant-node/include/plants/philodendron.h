#pragma once
// Philodendron — node identity + calibration. Non-secret; safe to commit.
// Selected at build time by `-D PLANT_PHILODENDRON` (see platformio.ini).

#define NODE_ID     "plant-philodendron"   // MQTT topics + HA device id
#define NODE_SLUG   "philodendron"         // entity_id prefix -> sensor.philodendron_*
#define NODE_NAME   "Philodendron"         // friendly name in Home Assistant

// Calibration for THIS plant's sensor. air floor ~339, 1015 ~ saturated soil.
#define CAL_DRY     350
#define CAL_WET     1015

// Power: battery deep sleep.
#define USE_DEEP_SLEEP
#define SLEEP_SECONDS   900                // 15 min between readings
