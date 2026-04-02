# HTTP API Reference

All endpoints are served on port **80** over HTTP.
Available on both:
- AP IP: `http://192.168.4.1` (during setup / portal mode)
- STA IP: `http://esp32-<mac>.local` (after WiFi connect)

All JSON responses include CORS headers (`Access-Control-Allow-Origin: *`).

---

## WiFi Setup

| Method | Endpoint  | Description                          |
|--------|-----------|--------------------------------------|
| GET    | `/`       | Redirect to `setup.html`             |
| GET    | `/scan`   | Scan nearby WiFi networks (JSON)     |
| POST   | `/save`   | Save WiFi credentials                |

### `GET /scan` Response
```json
[
  {"ssid":"MyNetwork","rssi":-55,"enc":3},
  {"ssid":"Other","rssi":-72,"enc":0}
]
```

### `POST /save` Body
```
ssid=MyNetwork&pass=mypassword
```

---

## Device Status

### `GET /status`
```json
{
  "connected": true,
  "ssid": "MyNetwork",
  "ip": "192.168.1.42",
  "rssi": -58,
  "internet": true,
  "mdns": "esp32-a1b2c3d4e5f6.local"
}
```

---

## LED Control

| Method | Endpoint  | Response                  |
|--------|-----------|---------------------------|
| GET    | `/state`  | `{"on":true}`             |
| GET    | `/on`     | `{"on":true}`             |
| GET    | `/off`    | `{"on":false}`            |
| GET    | `/toggle` | `{"on":<new-state>}`      |

---

## Relay Control

### Single relay (channel 1)

| Method | Endpoint        | Response             |
|--------|-----------------|----------------------|
| GET    | `/relay/state`  | `{"on":false}`       |
| GET    | `/relay/on`     | `{"on":true}`        |
| GET    | `/relay/off`    | `{"on":false}`       |
| GET    | `/relay/toggle` | `{"on":<new-state>}` |

### Per-channel (1-based, up to 4)

| Method | Endpoint              | Response             |
|--------|-----------------------|----------------------|
| GET    | `/relay/{n}/state`    | `{"on":false}`       |
| GET    | `/relay/{n}/on`       | `{"on":true}`        |
| GET    | `/relay/{n}/off`      | `{"on":false}`       |
| GET    | `/relay/{n}/toggle`   | `{"on":<new-state>}` |

---

## HX711 Weight Sensor

| Method | Endpoint     | Description                        |
|--------|--------------|------------------------------------|
| GET    | `/hx`        | Latest reading                     |
| GET    | `/hx/tare`   | Tare (zero) the scale              |
| GET    | `/hx/scale?k=<float>` | Set scale factor (counts/unit) |
| GET    | `/hx/config` | Get current scale and offset       |

### `GET /hx` Response
```json
{
  "value": 123.456,
  "raw": 456789,
  "age_ms": 120,
  "scale": 1.000000
}
```

### `GET /hx/tare` Response
```json
{"ok": true}
```

### `GET /hx/scale?k=2280.5` Response
```json
{"ok": true, "scale": 2280.500000}
```

### `GET /hx/config` Response
```json
{"scale": 2280.500000, "offset": 123456}
```

---

## Keypad

| Method | Endpoint | Description                            |
|--------|----------|----------------------------------------|
| GET    | `/key`   | Last single key pressed                |
| GET    | `/keys`  | Full input buffer                      |

### `GET /key` Response
```json
{"ok": true, "key": "5", "age_ms": 320}
```

### `GET /keys` Response
```json
{
  "ok": true,
  "data": "55991234",
  "view": "55991234",
  "len": 8,
  "seq": 2,
  "age_ms": 150
}
```
> `seq` increments each time `##` is pressed (newline/clear event).

---

## OTP / PIN

| Method | Endpoint            | Description              |
|--------|---------------------|--------------------------|
| GET    | `/otp/get`          | Get current ON/OFF PINs  |
| GET    | `/otp/set?on=5599&off=9955` | Update PINs    |
| GET    | `/otp/pool`         | Get offline OTP pool (all codes + count) |
| GET    | `/otp/pool/regen`   | Regenerate offline pool (new 6 codes)    |

### `GET /otp/get` Response
```json
{"on": "5599", "off": "9955"}
```

### `GET /otp/set?on=1234&off=4321` Response
```json
{"ok": true, "on": "1234", "off": "4321"}
```

### `GET /otp/pool` Response
```json
{"codes": ["1234", "5678", "2345", "6789", "3456", "7890"], "count": 6}
```

### `GET /otp/pool/regen` Response
```json
{"codes": ["4521", "7832", "1094", "6623", "9017", "3348"], "count": 6}
```

---

## Static Pages (served from LittleFS)

| URL                    | File                        |
|------------------------|-----------------------------|
| `/setup.html`          | WiFi onboarding             |
| `/remote.html`         | Full remote (MQTT + HTTP)   |
| `/remote-dark.html`    | Dark theme remote           |
| `/remote-light.html`   | Light theme remote          |
| `/remote-relay.html`   | Relay-only control          |
| `/remote-hx.html`      | Weight sensor view          |
| `/localcontroller.html`| Local HTTP control          |
