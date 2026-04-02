# ESP32 Courier Delivery Box Controller

An ESP32-based smart lock controller for a **courier delivery box** — remotely controls a solenoid lock via MQTT over TLS, monitors parcel weight via HX711, authenticates entry via 4x4 keypad PIN, and provides a web UI for remote management.

Built on ESP32 DevKit V1 with WiFi onboarding, MQTT broker (EMQX Cloud), LittleFS web pages, NVS credential storage, and OTA firmware update support.

---

## What This Project Does

This firmware turns an ESP32 into a smart controller for a **courier delivery box** (parcel locker). A courier can deliver a parcel into the box; the owner remotely unlocks and re-locks the box via a mobile browser or MQTT. The box also detects parcel presence via a weight sensor and supports PIN entry on a physical keypad.

## Features

- WiFi setup via captive portal (SoftAP + browser UI)
- MQTT over TLS (port 8883) with CA certificate validation — broker: EMQX Cloud
- Web remote control via browser (MQTT WebSocket port 8084)
- Solenoid lock control via relay (GPIO 26) — open/close remotely
- Microswitch door sensor (GPIO 13) — detects door open/close
- Box state machine — combines weight + door → auto-lock + MQTT events + audio
- I2S audio via MAX98357A amplifier — voice feedback ("Parcel received", "Please close door" etc.)
- HX711 load cell / weight sensor — detects if parcel is in box (25g threshold, EMA smoothed)
- 4x4 matrix keypad with PIN-based control (5599=ON, 9955=OFF)
- Up to 4 relay channels (expandable to 8)
- OTA (Over-the-Air) firmware update support
- mDNS hostname (`esp32-<mac>.local`)
- LittleFS for serving HTML pages and audio files from flash

---

## Hardware

| Component       | Detail                              | Status        |
|----------------|--------------------------------------|---------------|
| MCU            | ESP32 DevKit V1                      | Active        |
| Lock           | Solenoid lock (12V)                  | Wired — GPIO 26 via relay |
| Relay Module   | Single channel relay (active-high)   | Wired — GPIO 26 |
| Door Sensor    | Microswitch                          | Have it — GPIO 13 |
| Audio Amp      | MAX98357A I2S mono amplifier         | Have it — GPIO 27,14,25 |
| Speaker        | 4Ω/8Ω 2–3W                          | Have it |
| Weight Sensor  | HX711 load cell amplifier            | Simulated (`SIMULATE_WEIGHT=1`) |
| Keypad         | 4x4 matrix keypad                    | Active        |
| Flash Storage  | LittleFS (~960 KB)                   | Active        |
| MQTT Broker    | EMQX Cloud (TLS, port 8883/8084)     | Active        |

---

## Quick Start

### 1. Clone & Build

```bash
git clone https://github.com/er-ravipatel/ESP32-IOT-Controller.git
cd ESP32-IOT-Controller
git checkout OPT-based-led-on-off
pio run
```

### 2. Configure MQTT

Edit [`src/mqtt_config.cpp`](src/mqtt_config.cpp):

```cpp
const char* MQTT_HOST = "your-broker.emqxsl.com";
const char* MQTT_USER = "your-username";
const char* MQTT_PASS = "your-password";
```

Place your broker's CA certificate in [`include/certs.h`](include/certs.h).

### 3. Upload Firmware + Filesystem

```bash
pio run --target upload
pio run --target uploadfs
```

### 4. Connect to WiFi

1. On first boot, ESP32 creates a hotspot: `ESP32-Setup-XXXX` (password: `12345678`)
2. Join that network and open `http://192.168.4.1`
3. Select your WiFi network and enter the password
4. ESP32 connects and is reachable at `http://esp32-<mac>.local`

---

## Project Structure

```
ESP32-IOT-Controller/
├── src/
│   ├── main.cpp              # Entry point — orchestrates all modules
│   ├── wifi_config.cpp       # WiFi credentials (NVS storage)
│   ├── portal.cpp            # Web server + SoftAP + captive portal
│   ├── mqtt_min.cpp          # MQTT over TLS client
│   ├── mqtt_config.cpp       # Broker host, port, credentials, topics
│   ├── hx711_service.cpp     # HX711 weight sensor + MQTT publisher
│   ├── keypad_service.cpp    # 4x4 keypad scanner + OTP matching
│   ├── relay.cpp             # Single relay (channel 1 compat facade)
│   ├── relays.cpp            # Multi-channel relay controller
│   └── otp_config.cpp        # PIN storage in NVS
├── include/
│   ├── certs.h               # MQTT broker Root CA (PEM)
│   ├── client_certs.h        # Client cert/key for mTLS (optional)
│   ├── mqtt_config.h
│   ├── hx711_min.h / hx711_service.h
│   ├── keypad_service.h
│   ├── relay.h / relays.h
│   ├── otp_config.h
│   ├── portal.h
│   └── wifi_config.h
├── data/                     # LittleFS web pages
│   ├── setup.html            # WiFi onboarding page
│   ├── remote.html           # Full remote control (MQTT + HTTP)
│   ├── remote-dark.html      # Dark theme variant
│   ├── remote-light.html     # Light theme variant
│   ├── remote-relay.html     # Relay-only control
│   ├── remote-hx.html        # Weight sensor view
│   └── localcontroller.html  # Local HTTP control
├── platformio.ini            # Build configuration
└── partitions_littlefs.csv   # Flash partition layout
```

---

## Documentation

| File | Description |
|------|-------------|
| [CONTEXT.md](CONTEXT.md) | **Full project context** — read this first (AI-friendly summary) |
| [WIRING.md](WIRING.md) | Pin connections for all hardware including solenoid lock |
| [MQTT.md](MQTT.md) | MQTT topics reference |
| [API.md](API.md) | HTTP API endpoints |
| [SETUP.md](SETUP.md) | Detailed setup and configuration guide |

---

## Build Flags

Configured in [`platformio.ini`](platformio.ini):

| Flag | Default | Description |
|------|---------|-------------|
| `USE_MQTT_CA` | enabled | Validate broker with Root CA |
| `USE_MQTT_CLIENT_CERT` | disabled | Enable mutual TLS |
| `SIMULATE_WEIGHT=1` | 1 | Simulate HX711 without hardware |
| `LOCK_HW_PRESENT=0` | 0 | Enable relay/lock hardware |
| `RELAY1_PIN` | 26 | GPIO for relay channel 1 |
| `RELAY2_PIN` – `RELAY4_PIN` | -1 | GPIO for relay channels 2–4 |

---

## Current Status & Progress

### Done
- [x] Firmware builds and runs on ESP32 DevKit V1
- [x] WiFi onboarding via captive portal
- [x] MQTT over TLS connected to EMQX Cloud (`raa4b1c2.ala.eu-central-1.emqxsl.com`)
- [x] CA certificate updated to DigiCert Global Root G2 (for new EMQX deployment)
- [x] Solenoid lock physically wired to Relay 1 (GPIO 26)
- [x] All web HTML files updated with new broker address
- [x] Web UI (`remote.html`) made responsive for mobile/tablet
- [x] Keypad operational — PIN `5599` = LED ON, `9955` = LED OFF + audio
- [x] OTP PINs stored in NVS (changeable via MQTT / HTTP / web UI)
- [x] Microswitch door sensor code (GPIO 13)
- [x] MAX98357A I2S audio service (GPIO 27, 14, 25)
- [x] Box state machine — weight + door → auto-lock + MQTT events + audio
- [x] 7 MP3 audio clips generated via gTTS (`generate_audio.py`)
- [x] ARCHITECTURE.html — visual project architecture page
- [x] Documentation: README, WIRING, MQTT, API, SETUP, CONTEXT

### Pending
- [ ] Wire microswitch → GPIO 13 + GND
- [ ] Wire MAX98357A + speaker → GPIO 27, 14, 25
- [ ] Upload LittleFS: `pio run --target uploadfs` (close serial monitor first)
- [ ] Test audio — press PIN 5599 → hear "Access granted"
- [ ] Wire real HX711 load cell → set `SIMULATE_WEIGHT=0` and rebuild
- [ ] Add keypad PIN to control the relay/lock directly (not just LED)
- [ ] Configure Relay 2–4 pins if multi-channel relay is used

---

## Key Decisions & Context

| Decision | Detail |
|----------|--------|
| Lock type | Solenoid (12V, normally locked, energize to open) |
| Relay polarity | Active-HIGH (`RELAY_ACTIVE_HIGH=1`) — change to 0 for blue optocoupler boards |
| Broker | EMQX Cloud — `raa4b1c2.ala.eu-central-1.emqxsl.com` port 8883 (ESP32) / 8084 (browser WSS) |
| Auth | MQTT username/password + TLS CA validation |
| Keypad PINs | `5599` = ON, `9955` = OFF — stored in NVS, changeable without reflashing |
| Weight sensor | Simulated until real HX711 + load cell is wired |
| OTA | Supported via dual app partitions (app0/app1) |

---

## License

MIT
