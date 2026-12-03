# MQTT Contract — Plant Monitoring System

**Contract version: v1.0.0** · Machine-readable state schema: [`state.schema.json`](state.schema.json)

> Semver for the interface: a **minor** bump adds an optional field or topic; a
> **major** bump renames, removes, or retypes anything. A node and a hub that
> share the same MAJOR version interoperate. Validate a node's `state` payload
> against `state.schema.json` with any JSON Schema 2020-12 validator (or in CI).
>
> **Reference hub:** Home Assistant (MQTT discovery). Other hubs may consume the
> same `plants/#` topics directly.


This document is the **interface between the two codebases**:

- **`plant-node`** (ESP32-C3 firmware) — *publishes* to these topics.
- **`plant-hub`** (Raspberry Pi / Home Assistant) — *subscribes* and auto-creates entities.

Both repos must agree on everything here. If you change a topic, payload field, or
identifier, change it in this file first, then update both sides.

---

## 1. Identifiers

Each physical node (one per plant) is configured with three related names:

| Name | Example | Used for |
|---|---|---|
| `NODE_ID` | `plant-monstera` | MQTT topics, Home Assistant device `identifiers`, `unique_id` prefix. Must be globally unique, no spaces. |
| `NODE_SLUG` | `monstera` | Prefix for Home Assistant `entity_id`s (e.g. `sensor.monstera_moisture_pct`). Lowercase, no spaces. |
| `NODE_NAME` | `Monstera` | Friendly display name of the device in Home Assistant. |

Rule of thumb: `NODE_ID` is the machine key, `NODE_NAME` is what you read, `NODE_SLUG`
is what appears in entity IDs.

---

## 2. Topic map

All topics for one node, using `plant-monstera` as the example:

| Purpose | Topic | Direction | Retained |
|---|---|---|---|
| **State** (all readings, one JSON blob) | `plants/plant-monstera/state` | node → hub | no |
| **Availability** (online/offline) | `plants/plant-monstera/status` | node → hub (+ broker LWT) | yes |
| **Discovery** (one per entity) | `homeassistant/sensor/plant-monstera/<key>/config` | node → hub | yes |

The `homeassistant/` discovery prefix is Home Assistant's default. The `plants/`
namespace is ours and keeps project data out of HA's namespace.

---

## 3. State payload

Published to `plants/<NODE_ID>/state` as a single JSON object. One publish carries
every reading — cheaper on airtime and ideal for battery/deep-sleep nodes.

```json
{
  "moisture_raw": 820,
  "moisture_pct": 47,
  "temperature": 21.5,
  "light_raw": 1450,
  "rssi": -62
}
```

| Field | Type | Unit | Notes |
|---|---|---|---|
| `moisture_raw` | int \| null | — | Raw STEMMA capacitive value (~200 dry … ~2000 wet). `null` if sensor absent. |
| `moisture_pct` | int \| null | % | Calibrated 0–100 from `CAL_DRY`/`CAL_WET`. `null` if sensor absent. |
| `temperature` | float \| null | °C | STEMMA onboard temp (±2 °C). `null` if sensor absent. |
| `light_raw` | int | — | LDR divider, 12-bit ADC (0–4095). Higher = more light. |
| `rssi` | int | dBm | WiFi signal — handy diagnostic. |

Fields may be `null` when the soil sensor isn't connected yet (proof-of-concept
stage). The hub tolerates nulls — the affected entities simply show *unknown*.

---

## 4. Availability (Last Will & Testament)

- On connect, the node publishes `online` (retained) to `plants/<NODE_ID>/status`.
- The node registers an MQTT **LWT** so the broker publishes `offline` (retained) to
  the same topic if the node drops without a clean disconnect.
- Every discovery payload references this topic via `availability_topic`, so all of a
  plant's entities go unavailable together when the node is down.

**Deep-sleep caveat:** a battery node that deep-sleeps disconnects on *every* cycle,
which would make LWT flap it to `offline` constantly. For those nodes, drop the
availability topic and rely on `expire_after` instead (see §6). The PoC firmware is
always-on (USB powered), so it uses the LWT availability model.

---

## 5. Retain & QoS conventions

| Message | Retain | Why |
|---|---|---|
| Discovery config | **true** | HA must see it even if it restarts after the node. |
| Availability (`status`) | **true** | New subscribers learn current state immediately. |
| State | false | Fresh reading each cycle; `expire_after` guards staleness. |

QoS 0 everywhere is fine for this project.

---

## 6. Discovery payloads

Published **once per entity at node startup**, retained, to
`homeassistant/sensor/<NODE_ID>/<key>/config`. Home Assistant reads these and creates
the entities automatically — no manual dashboard wiring per plant.

The shared `device` block (identical across a node's entities) groups them under one
device card in HA.

Full example — `homeassistant/sensor/plant-monstera/moisture_pct/config`:

```json
{
  "name": "Moisture",
  "unique_id": "plant-monstera_moisture_pct",
  "object_id": "monstera_moisture_pct",
  "state_topic": "plants/plant-monstera/state",
  "value_template": "{{ value_json.moisture_pct }}",
  "unit_of_measurement": "%",
  "device_class": "moisture",
  "state_class": "measurement",
  "availability_topic": "plants/plant-monstera/status",
  "payload_available": "online",
  "payload_not_available": "offline",
  "expire_after": 180,
  "device": {
    "identifiers": ["plant-monstera"],
    "name": "Monstera",
    "model": "ESP32-C3 Plant Node",
    "manufacturer": "DIY",
    "sw_version": "0.1.0"
  }
}
```

### Entities each node advertises

| `<key>` | name | device_class | unit | diagnostic | value_template |
|---|---|---|---|---|---|
| `moisture_pct` | Moisture | `moisture` | % | no | `{{ value_json.moisture_pct }}` |
| `moisture_raw` | Moisture (raw) | — | — | yes | `{{ value_json.moisture_raw }}` |
| `temperature` | Temperature | `temperature` | °C | no | `{{ value_json.temperature }}` |
| `light_raw` | Light | — | — | no | `{{ value_json.light_raw }}` |
| `rssi` | WiFi Signal | `signal_strength` | dBm | yes | `{{ value_json.rssi }}` |

> `moisture_pct` is only meaningful once you've set real `CAL_DRY`/`CAL_WET` values.
> Until then, use `moisture_raw` and watch the numbers move. `light_raw` and the raw
> moisture are left unitless on purpose — a raw ADC count isn't lux or a percentage, so
> we don't mislabel it with a device class that expects real units.

---

## 7. Resulting Home Assistant entity IDs

With `NODE_SLUG = monstera`, HA creates:

- `sensor.monstera_moisture_pct`
- `sensor.monstera_moisture_raw`
- `sensor.monstera_temperature`
- `sensor.monstera_light_raw`
- `sensor.monstera_rssi`

The hub's automations reference these exact IDs, so **`NODE_SLUG` and the `<key>`
names above are load-bearing** — keep them in sync across both repos.

---

## 8. Adding a new plant

1. Copy `include/config.example.h` → `config.h` in a fresh build (or reflash the same
   board) and set a new unique `NODE_ID` / `NODE_SLUG` / `NODE_NAME`.
2. Set that plant's `CAL_DRY` / `CAL_WET` from its dry/wet calibration.
3. Flash. On boot it publishes its own discovery configs and the plant appears in HA
   as a new device with its five entities — no hub changes needed for the entities.
4. (Optional) Add an alert automation for the new plant in
   `plant-hub/homeassistant/packages/plant_monitoring.yaml`.
