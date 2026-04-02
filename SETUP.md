# Setup & Configuration Guide

## Requirements

- [PlatformIO](https://platformio.org/) (VS Code extension or CLI)
- ESP32 DevKit V1
- USB cable (data, not charge-only)

---

## 1. Clone the Repository

```bash
git clone https://github.com/er-ravipatel/ESP32-IOT-Controller.git
cd ESP32-IOT-Controller
git checkout OPT-based-led-on-off
```

---

## 2. Configure MQTT Broker

Edit [`src/mqtt_config.cpp`](src/mqtt_config.cpp):

```cpp
const char* MQTT_HOST    = "raa4b1c2.ala.eu-central-1.emqxsl.com";
const uint16_t MQTT_PORT = 8883;
const char* MQTT_USER    = "your-username";
const char* MQTT_PASS    = "your-password";
const char* MQTT_CLIENT_ID = ""; // leave empty to auto-generate from MAC
```

---

## 3. Add CA Certificate

1. Download the CA certificate from your **EMQX Cloud dashboard → Deployment Overview → CA Certificate**
2. Paste the PEM content into [`include/certs.h`](include/certs.h):

```cpp
static const char MQTT_ROOT_CA_PEM[] PROGMEM = R"PEM(
-----BEGIN CERTIFICATE-----
<paste your certificate here>
-----END CERTIFICATE-----
)PEM";
```

---

## 4. Configure Hardware Pins (optional)

Override default pins in [`platformio.ini`](platformio.ini) under `build_flags`:

```ini
build_flags =
  -DRELAY1_PIN=26
  -DRELAY2_PIN=27
  -DRELAY3_PIN=14
  -DRELAY4_PIN=12
  -DHX711_DOUT_PIN=32
  -DHX711_SCK_PIN=33
  -DKEYPAD_ROW_PINS="{15,4,5,18}"
  -DKEYPAD_COL_PINS="{19,21,22,23}"
```

Enable hardware that is physically connected:
```ini
  -DSIMULATE_WEIGHT=0   ; set to 0 when real HX711 is wired
  -DLOCK_HW_PRESENT=1   ; set to 1 when relay/lock is wired
```

---

## 5. Build

```bash
pio run
```

Expected output:
```
RAM:   15.1% (49,480 / 327,680 bytes)
Flash: 65.1% (1,023,553 / 1,572,864 bytes)
[SUCCESS]
```

---

## 6. Upload Firmware

Connect your ESP32 via USB, then:

```bash
pio run --target upload
```

---

## 7. Upload Web Files (LittleFS)

```bash
pio run --target uploadfs
```

> This uploads all files from the `data/` folder to the ESP32 flash filesystem.
> Must be done at least once, or the web pages won't load.

---

## 8. First Boot — WiFi Setup

1. ESP32 boots and starts a hotspot: `ESP32-Setup-XXXX` (password: `12345678`)
2. On your phone/PC, join that WiFi network
3. Open browser → `http://192.168.4.1` (or any URL — captive portal redirects automatically)
4. Select your home WiFi, enter the password, click **Save & Connect**
5. ESP32 saves credentials to NVS and connects

After connecting, the device is reachable at:
- `http://esp32-<mac>.local` (mDNS)
- Or the IP shown on the Serial monitor

---

## 9. Open the Remote UI

Open in browser:
```
http://esp32-<mac>.local/remote.html
```

Or open `data/remote.html` directly in any browser — it connects via MQTT WebSocket (no device required for UI to load).

---

## 10. OTP / PIN Setup

Default PINs (stored in NVS):
- **LED ON:** `5599`
- **LED OFF:** `9955`

To change PINs:
- Via web: open `remote.html` → Settings → Load OTP / Save OTP
- Via MQTT: publish to `esp32/otp/set` with `{"on":"1234","off":"4321"}`
- Via HTTP: `GET /otp/set?on=1234&off=4321`

---

## Serial Monitor

```bash
pio device monitor
```

Baud rate: `115200`

Sample boot output:
```
ESP32 Wi-Fi + LED status
==== ESP32 Setup Portal ====
AP SSID: ESP32-Setup-A1B2
AP Pass: 12345678
AP IP:   192.168.4.1
Captive DNS: active
Connecting to 'MyNetwork'......
Connected. IP: 192.168.1.42
RSSI: -54 dBm
mDNS: hostname http://esp32-a1b2c3d4e5f6.local
MQTT: connecting (TLS, CA-validated) to raa4b1c2.ala.eu-central-1.emqxsl.com:8883
MQTT: connected
```

---

## OTA Firmware Update

The partition table includes two app slots (`app0` / `app1`) for OTA updates.
OTA can be triggered programmatically via the Arduino `Update` library or ESP-IDF OTA API.

---

## Resetting WiFi Credentials

To clear saved WiFi and force the setup portal again, call `WifiConfig::clear()` from code,
or add a button/endpoint that calls it and reboots the device.
