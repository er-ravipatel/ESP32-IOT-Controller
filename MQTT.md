# MQTT Reference

## Broker Configuration

| Setting    | Value                                      |
|-----------|---------------------------------------------|
| Host       | `raa4b1c2.ala.eu-central-1.emqxsl.com`    |
| Port (TLS) | `8883` — ESP32 firmware                    |
| Port (WSS) | `8084` — Browser / web remote              |
| Path       | `/mqtt` (WebSocket only)                   |
| Username   | `ESP32-LOCK-VIK`                           |
| TLS        | Root CA validated (`USE_MQTT_CA`)          |
| Client ID  | Auto-generated: `esp32-RAVI-<MAC>`         |

---

## Topics

### LED Control

| Topic              | Direction       | Payload                        |
|--------------------|----------------|--------------------------------|
| `esp32/led/cmd`    | Subscribe (RX) | `ON`, `OFF`, `TOGGLE`, `1`, `0` |
| `esp32/led/state`  | Publish (TX)   | `{"on":true}` — retained       |

---

### Relay Control

#### Single relay (channel 1 / compat)

| Topic               | Direction       | Payload                        |
|---------------------|----------------|--------------------------------|
| `esp32/relay/cmd`   | Subscribe (RX) | `ON`, `OFF`, `TOGGLE`, `1`, `0` |
| `esp32/relay/state` | Publish (TX)   | `{"on":true}` — retained       |

#### Per-channel (1-based index)

| Topic                    | Direction       | Payload                        |
|--------------------------|----------------|--------------------------------|
| `esp32/relay/{n}/cmd`    | Subscribe (RX) | `ON`, `OFF`, `TOGGLE`, `1`, `0` |
| `esp32/relay/{n}/state`  | Publish (TX)   | `{"on":true}` — retained       |

> Example: `esp32/relay/2/cmd` → `ON` turns on relay channel 2.

---

### HX711 Weight Sensor

| Topic                 | Direction     | Payload                                           |
|-----------------------|--------------|---------------------------------------------------|
| `esp32/hx711/weight`  | Publish (TX) | `{"value":123.456,"raw":456789,"unit":"units"}`   |

- Published every **800 ms** when MQTT is connected
- `value` = smoothed reading (EMA α=0.20)
- `raw` = unscaled ADC value
- `unit` = `"units"` by default; rename in UI after calibration

---

### OTP / PIN Management

| Topic              | Direction       | Payload (JSON)                                      |
|--------------------|----------------|-----------------------------------------------------|
| `esp32/otp/get`    | Subscribe (RX) | `{"reply":"<response-topic>"}`                      |
| `esp32/otp/set`    | Subscribe (RX) | `{"on":"5599","off":"9955","reply":"<topic>"}`      |
| `esp32/otp/resp/<clientId>` | Publish (TX) | `{"on":"5599","off":"9955"}` or `{"ok":true,...}` |
| `esp32/otp/on/state` | Publish (TX) | `{"pin":"XXXX"}` — retained, current unlock PIN, updates after each use |
| `esp32/otp/pool`   | Publish (TX)   | `{"codes":["1234",...],"count":N}` — retained, offline OTP pool |
| `esp32/otp/pool/regen` | Subscribe (RX) | any payload — regenerates offline pool, publishes new codes |
| `esp32/otp/display` | Subscribe (RX) | digit string e.g. `"1234"` — ESP32 plays each digit via speaker |

> The `reply` field is optional. If omitted, the device replies to `esp32/otp/resp/<its-client-id>`.

---

### Box State Machine Events

Published by `src/box_state.cpp` — combines door sensor + weight sensor.

| Topic | Direction | Payload | Notes |
|-------|-----------|---------|-------|
| `esp32/box/door` | Publish (TX) | `{"open":true/false}` | Retained — door state |
| `esp32/box/parcel` | Publish (TX) | `{"present":true,"weight":523.4}` | Retained — parcel state |
| `esp32/box/event` | Publish (TX) | `{"type":"<event>"}` | Not retained — instant events |

#### Event Types (`esp32/box/event`)

| Event | When |
|-------|------|
| `door_opened` | Door opens |
| `door_closed_empty` | Door closes, no parcel inside |
| `parcel_received` | Parcel placed in box (weight > 25g, door open) |
| `parcel_secured` | Door closed with parcel — relay auto-locked |
| `parcel_retrieved` | Owner removes parcel |
| `parcel_removed` | Parcel removed before door was closed |
| `door_left_open` | Door open > 30s, no parcel |
| `door_left_open_with_parcel` | Door open > 30s, parcel inside |

#### Box State Machine Flow
```
IDLE
 └─ door opens ──────────────────────────► DOOR_OPEN
                                               │
                        parcel detected (>25g) ├──────► PARCEL_IN_OPEN
                        (audio: received.mp3)  │              │
                                               │    door closes → auto-lock
                        door closes (empty)    │    (audio: locked.mp3)
                              │                │              │
                              ▼                │              ▼
                            IDLE ◄─────────────┘       PARCEL_SECURED
                                                              │
                                               parcel removed (owner retrieves)
                                                              │
                                                              ▼
                                                            IDLE
```

---

## State Heartbeat

LED state and relay state are re-published every **30 seconds** as a heartbeat, even without a command. This keeps retained messages fresh.

---

## Connection Behaviour

| Scenario            | Behaviour                                      |
|---------------------|------------------------------------------------|
| WiFi not connected  | MQTT does not attempt connection               |
| WiFi just connected | 3 second settle delay, then MQTT connects      |
| MQTT connect fails  | Exponential backoff: 5s → 10s → ... → 60s max |
| MQTT reconnects     | Resubscribes all topics, republishes state     |
| TLS (no CA)         | `setInsecure()` used if `USE_MQTT_CA` not set  |

---

## Testing with MQTTX or mosquitto_pub

```bash
# Turn LED on
mosquitto_pub -h raa4b1c2.ala.eu-central-1.emqxsl.com -p 8883 \
  --cafile ca.crt -u ESP32-LOCK-VIK -P "lkj082A%SD524" \
  -t esp32/led/cmd -m ON

# Turn relay 1 on
mosquitto_pub ... -t esp32/relay/1/cmd -m ON

# Subscribe to weight readings
mosquitto_sub ... -t esp32/hx711/weight
```
