# Project Context — Courier Delivery Box Lock Controller

This file captures the full project context, decisions made, current status, and next steps.
Any AI assistant working on this project should read this file first.

---

## What We Are Building

A **smart lock controller for a courier delivery box** (parcel locker).

The idea:
- A courier arrives and places a parcel inside the box
- The box owner (remotely, via phone/browser) unlocks the solenoid lock to allow access
- After delivery, the owner re-locks the box
- A weight sensor confirms whether a parcel is inside the box
- A physical keypad on the box allows PIN-based local entry

The ESP32 is the brain — it connects to WiFi, talks to an MQTT broker over TLS, serves a web UI, reads the weight sensor, and drives the relay/lock.

---

## Hardware In Use

| Component | Detail | GPIO | Status |
|-----------|--------|------|--------|
| MCU | ESP32 DevKit V1 | — | Active |
| Solenoid Lock | 12V, NO wiring | — | **Wired** |
| Relay Module | Single channel, active-high | **26** | **Wired** |
| HX711 Load Cell | Weight sensor | DOUT=32, SCK=33 | Simulated (`SIMULATE_WEIGHT=1`) |
| 4x4 Keypad | Matrix keypad | Rows: 15,4,5,18 / Cols: 19,21,22,23 | Active |
| Onboard LED | Status indicator | **2** | Active |

### Solenoid Lock Wiring (done)
```
ESP32 GPIO 26 ──► Relay IN
ESP32 5V      ──► Relay VCC
ESP32 GND     ──► Relay GND
Relay COM     ──► 12V supply (+)
Relay NO      ──► Solenoid Lock (+)
12V supply(–) ──► Solenoid Lock (–)
```
- Lock is **unpowered = locked**, **relay energized = unlocked**
- Relay is active-HIGH (`RELAY_ACTIVE_HIGH=1`)

---

## MQTT Broker

| Setting | Value |
|---------|-------|
| Provider | EMQX Cloud |
| Host | `raa4b1c2.ala.eu-central-1.emqxsl.com` |
| ESP32 Port (TLS) | `8883` |
| Browser Port (WSS) | `8084` |
| WSS Path | `/mqtt` |
| Username | `ESP32-LOCK-VIK` |
| Client ID | Auto: `esp32-RAVI-<MAC>` |
| TLS | CA validated — DigiCert Global Root G2 |

Credentials are in `src/mqtt_config.cpp`. CA cert PEM is in `include/certs.h`.

---

## Firmware Build Flags (`platformio.ini`)

| Flag | Current Value | Notes |
|------|--------------|-------|
| `USE_MQTT_CA` | enabled | TLS CA validation on |
| `SIMULATE_WEIGHT` | `1` | Change to `0` when real HX711 wired |
| `LOCK_HW_PRESENT` | `0` | **Change to `1`** — lock is now physically wired |
| `RELAY1_PIN` | `26` | Solenoid lock relay |
| `RELAY2_PIN`–`RELAY4_PIN` | `-1` | Not configured |
| `RELAY_ACTIVE_HIGH` | `1` (default) | Change to `0` if using blue optocoupler relay board |

---

## Key Source Files

| File | Purpose |
|------|---------|
| `src/main.cpp` | Entry point — orchestrates all modules |
| `src/mqtt_config.cpp` | Broker host, port, credentials |
| `include/certs.h` | MQTT broker Root CA (DigiCert Global Root G2 PEM) |
| `src/portal.cpp` | Web server, HTTP API, SoftAP captive portal |
| `src/mqtt_min.cpp` | MQTT TLS client — subscribe/publish, reconnect logic |
| `src/relay.cpp` | Single relay facade (GPIO 26 = lock) |
| `src/relays.cpp` | Multi-channel relay controller |
| `src/hx711_service.cpp` | Weight sensor reader, MQTT publisher |
| `src/keypad_service.cpp` | Keypad scanner, OTP/PIN matching |
| `src/otp_config.cpp` | PIN storage in NVS |
| `src/wifi_config.cpp` | WiFi credentials in NVS |
| `data/remote.html` | Main web remote UI (responsive, MQTT + HTTP) |
| `data/remote-relay.html` | Relay-only control page |
| `data/remote-hx.html` | Weight sensor live view |
| `platformio.ini` | PlatformIO build configuration |

---

## HTTP API (quick reference)

| Endpoint | What it does |
|----------|-------------|
| `GET /relay/on` | Open lock (relay ON) |
| `GET /relay/off` | Close lock (relay OFF) |
| `GET /relay/toggle` | Toggle lock |
| `GET /relay/state` | Get current relay state |
| `GET /hx` | Get weight reading |
| `GET /state` | Get LED state |
| `GET /otp/get` | Get current PINs |
| `GET /otp/set?on=XXXX&off=YYYY` | Set PINs |
| `GET /status` | WiFi/network status |

Full API: see [API.md](API.md)

---

## MQTT Topics (quick reference)

| Topic | Direction | Payload |
|-------|-----------|---------|
| `esp32/relay/cmd` | → ESP32 | `ON` / `OFF` / `TOGGLE` |
| `esp32/relay/state` | ← ESP32 | `{"on":true}` (retained) |
| `esp32/relay/1/cmd` | → ESP32 | Same as above (channel 1) |
| `esp32/led/cmd` | → ESP32 | `ON` / `OFF` / `TOGGLE` |
| `esp32/led/state` | ← ESP32 | `{"on":true}` (retained) |
| `esp32/hx711/weight` | ← ESP32 | `{"value":123.4,"raw":456789,"unit":"units"}` every 800ms |
| `esp32/otp/set` | → ESP32 | `{"on":"5599","off":"9955"}` |

Full topics: see [MQTT.md](MQTT.md)

---

## Keypad Behaviour

| Key Sequence | Action |
|-------------|--------|
| `5599` | Onboard LED ON |
| `9955` | Onboard LED OFF |
| `##` | Clear input buffer |
| `**` | Backspace one character |

> Keypad does **not** yet control the relay/lock directly. This is a planned future addition.
> PINs are stored in NVS and can be changed without reflashing.

---

## Web UI Pages (served from ESP32 LittleFS)

| URL | Description |
|-----|-------------|
| `http://esp32-<mac>.local/remote.html` | Full remote — relay, LED, weight, settings |
| `http://esp32-<mac>.local/remote-relay.html` | Relay/lock control only |
| `http://esp32-<mac>.local/remote-hx.html` | Weight sensor live view |
| `http://esp32-<mac>.local/remote-dark.html` | Dark theme remote |
| `http://esp32-<mac>.local/setup.html` | WiFi onboarding |

All pages connect to MQTT broker via WSS (port 8084). `remote.html` is responsive (mobile/tablet/desktop).

---

## Current Progress

### Completed
- [x] Firmware builds successfully (PlatformIO, ESP32 Arduino framework)
- [x] WiFi onboarding via captive portal working
- [x] MQTT over TLS connected to EMQX Cloud
- [x] CA certificate updated — DigiCert Global Root G2
- [x] Solenoid lock physically wired to Relay 1 (GPIO 26)
- [x] All HTML web files updated with correct broker address
- [x] Web UI `remote.html` made fully responsive (mobile + tablet)
- [x] Keypad operational (LED control via PIN)
- [x] NVS-based OTP PIN storage working
- [x] Documentation: README, WIRING, MQTT, API, SETUP, CONTEXT

### Pending / Next Steps
- [ ] **Set `LOCK_HW_PRESENT=1`** in `platformio.ini` — rebuild + upload firmware
- [ ] **Upload LittleFS**: `pio run --target uploadfs` (for updated web pages)
- [ ] Wire real HX711 load cell, then set `SIMULATE_WEIGHT=0`
- [ ] Add keypad PIN to directly control relay/lock (not just LED)
- [ ] Configure `RELAY2_PIN`–`RELAY4_PIN` if additional relays needed

---

## Development Environment

| Tool | Detail |
|------|--------|
| IDE | VS Code with PlatformIO extension |
| Framework | Arduino for ESP32 |
| Build | `pio run` |
| Upload firmware | `pio run --target upload` |
| Upload web files | `pio run --target uploadfs` |
| Serial monitor | `pio device monitor` (baud: 115200) |
| Board | `esp32doit-devkit-v1` |

---

## Libraries Used

| Library | Version | Purpose |
|---------|---------|---------|
| PubSubClient | ^2.8 | MQTT client |
| ArduinoJson | ^6.21.0 | JSON serialization |
| HX711 | ^0.7.5 | Load cell driver |
| Keypad | ^3.1.1 | Matrix keypad scanner |

---

## Documentation Files

| File | Description |
|------|-------------|
| [README.md](README.md) | Project overview, features, hardware, quick start, status |
| [CONTEXT.md](CONTEXT.md) | This file — full context for AI assistants and new contributors |
| [WIRING.md](WIRING.md) | All hardware pin connections including solenoid lock wiring |
| [MQTT.md](MQTT.md) | MQTT broker config and all topics |
| [API.md](API.md) | Full HTTP API reference |
| [SETUP.md](SETUP.md) | Step-by-step setup guide |
