# Battery power & deep sleep

How to run a plant node on a battery instead of USB. Battery only makes sense
**with deep sleep enabled** — an always-on node keeps WiFi up (~80–100 mA) and
would flatten any pack in hours. Enable deep sleep first (below), then add the battery.

Power model: **swap-and-charge with 4× AA NiMH.** No charger is built into the node.
When the pack runs low you pop the cells out, recharge them in a standalone AA
charger, and drop in charged spares. NiMH is simple and safe here — no protected-cell
requirement and no Li-ion fire risk — and cells/charger are a one-time + surplus buy.

## 1. Enable deep sleep (firmware)

In `include/config.h`, add:

```c
#define USE_DEEP_SLEEP
#define SLEEP_SECONDS   900      // 15 min between readings; raise to save power
```

Reflash. The node now wakes → connects → reads → publishes → sleeps. It drops the
MQTT LWT and the firmware auto-sets each entity's `expire_after` to
`3 * SLEEP_SECONDS + 120s`, so Home Assistant won't flag the plant "unavailable"
between naps. See `../../contract/MQTT_CONTRACT.md` section 4. The firmware doesn't care what
feeds the 5V pin, so nothing here changes between USB, 18650, or AA packs.

> While testing, watch the serial monitor: you'll see one wake cycle print, then
> `Sleeping 900s.` and the port will go quiet until the next wake (the USB serial
> device disappears during sleep — normal).

## 2. Why 4 cells (voltage math)

One AA NiMH is only **1.2 V** — nowhere near the ~3.3 V the C3 needs. NiMH makes
voltage by stacking cells in series:

| Pack | Nominal | Fresh off charger | Nearly empty |
|---|---|---|---|
| 3× AA | 3.6 V | ~4.3 V | ~3.0 V  ← sags below the regulator's floor, browns out early |
| **4× AA** | **4.8 V** | ~5.6 V | ~4.0 V  ← stays above the floor the whole way |

So **4× AA in series** is the pack. Fed into the board's **5V pin**, the onboard
regulator drops it to 3.3 V across the entire discharge. Don't go to 5 cells — fresh
off the charger 4 already reach ~5.6 V, near the regulator's input ceiling.

## 3. Bill of materials

Per node:

| Part | What you have / get | Notes |
|---|---|---|
| Battery | **4× AA NiMH, low-self-discharge** (e.g. AmazonBasics 2400 mAh pre-charged) | LSD "pre-charged" types hold charge far better than old NiMH. |
| Holder | **4× AA holder, series, with bare wire leads** | Series output ~4.8 V. Bare leads solder to the board. |
| Power switch | SPDT/SPST small switch | You already have these; any rated well above ~100 mA. |

Shared, one-time:

| Part | Notes |
|---|---|
| AA NiMH charger (XTAR or similar) | **Must support Ni-MH / AA** — some XTAR models are Li-ion only. Confirm the spec lists Ni-MH. |

Buy a couple of spare AA sets so one's charging while the other runs.

## 4. Wiring

```
4x AA holder (+) ──► [switch] ──► ESP32-C3  5V pin
4x AA holder (-) ─────────────────► ESP32-C3  GND
```

- Pack (+) into the **5V pin** (not 3V3) — the onboard regulator handles 4.0–5.6 V.
- The node is **never charged in place** — USB-to-board is only for flashing. Recharge
  by switching the node off and moving the cells to the external charger.
- **Flashing safety:** don't have the pack feeding the 5V pin *and* a USB cable in the
  board's USB-C at the same time — the two sources fight. Flip the switch **off**
  before plugging in USB to flash, then back on.

## 5. The power-LED mod (biggest battery-life factor)

These cheap boards have an **always-on red power LED** and regulator idle draw that
together pull ~1–3 mA even in deep sleep — which dwarfs the C3's own ~5–15 µA and can
cut runtime 3–4x. For real battery life, **desolder the power LED** (or cut its series
resistor). Leave the chip's own RGB LED alone — that's software-off in sleep.

## 6. Runtime, roughly

Assumptions: ~5 s awake per cycle at ~80 mA, 15-min interval, 2400 mAh pack.

| Deep-sleep idle draw | Est. runtime per charge |
|---|---|
| ~1.5 mA (power LED left on) | ~5–6 weeks |
| ~30 µA (power LED removed) | ~5–6 months |

Ballpark only. The linear regulator burns the gap between pack voltage and 3.3 V as
heat (so a 4.8 V pack is a bit less efficient than a 3.7 V Li-ion), and NiMH
self-discharge trims the long end — but low-self-discharge cells keep that modest.
Longer `SLEEP_SECONDS` extends life roughly linearly. Measure with a multimeter in
series once built.
