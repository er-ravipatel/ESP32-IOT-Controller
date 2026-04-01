# Wiring Guide

## Project: Courier Delivery Box Lock Controller

This ESP32 controls a solenoid lock on a courier delivery box. The relay (GPIO 26) drives the solenoid. A microswitch (GPIO 13) detects door open/close. A weight sensor (HX711) detects parcel presence. A 4x4 keypad allows PIN-based local entry. A MAX98357A I2S amplifier + speaker provides audio feedback.

---

## ESP32 DevKit V1 Pin Map

### Onboard LED

| Signal    | GPIO |
|-----------|------|
| LED       | 2    |

> Active-high by default. Change `LED_ACTIVE_HIGH` in `main.cpp` and `portal.cpp` if your board uses active-low.

---

### HX711 — Load Cell Amplifier

| HX711 Pin | ESP32 GPIO |
|-----------|-----------|
| DOUT      | 32        |
| SCK       | 33        |
| VCC       | 3.3V or 5V |
| GND       | GND       |

Override pins via build flags:
```ini
build_flags =
  -DHX711_DOUT_PIN=32
  -DHX711_SCK_PIN=33
```

---

### 4x4 Matrix Keypad

Pins are assigned as a **sequential block on the left side** of the ESP32 (GPIO16→23), so all 8 keypad wires connect to adjacent pins with no jumping around.

| Keypad | ESP32 GPIO | Board Label | Left-side position (top→bottom) |
|--------|-----------|-------------|--------------------------------|
| Row 1  | 16        | RX2         | pos 6  |
| Row 2  | 5         | D5          | pos 8  |
| Row 3  | 17        | TX2         | pos 7  |
| Row 4  | 18        | D18         | pos 9  |
| Col 1  | 19        | pos 10 |
| Col 2  | 21        | pos 11 |
| Col 3  | 22        | pos 14 (after RX/TX serial pins) |
| Col 4  | 23        | pos 15 |

> Rows and first 2 cols are fully consecutive. Col 3–4 are separated by RX0/TX0 (serial monitor pins — cannot be used).

**Keymap:**

```
1  2  3  A
4  5  6  B
7  8  9  C
*  0  #  D
```

Override pins via build flags:
```ini
build_flags =
  -DKEYPAD_ROW_PINS="{16,5,17,18}"
  -DKEYPAD_COL_PINS="{19,21,22,23}"
```

---

### Relay Module → Solenoid Lock (WIRED)

**Relay 1 (GPIO 25) is wired and controls the solenoid lock.**

#### ESP32 → Relay Module

| ESP32 Pin | Relay Module Pin |
|-----------|-----------------|
| GPIO 25   | IN (signal)     |
| 5V        | VCC             |
| GND       | GND             |

#### Relay Module → Solenoid Lock (12V)

| Relay Terminal | Connect to              |
|----------------|------------------------|
| COM            | 12V supply (+)          |
| NO             | Solenoid lock (+) wire  |
| *(separate)*   | Solenoid lock (–) wire → 12V supply (–) |

> Use **NO** (Normally Open): lock is **unpowered = locked**, **powered = unlocked**.
> Power the solenoid from a **separate 12V supply** — never from ESP32.

#### Multi-channel (Relay 2–4 — not yet configured)

| Relay Channel | ESP32 GPIO | Default |
|---------------|-----------|---------|
| Relay 1       | 25        | Wired (solenoid lock) |
| Relay 2       | -1        | not set |
| Relay 3       | -1        | not set |
| Relay 4       | -1        | not set |

To enable Relay 2–4, add to `build_flags` in `platformio.ini`:
```ini
  -DRELAY2_PIN=27
  -DRELAY3_PIN=14
  -DRELAY4_PIN=12
```

> Default polarity is **active-high** (`RELAY_ACTIVE_HIGH=1`). For active-low (blue optocoupler) relay modules:
```ini
  -DRELAY_ACTIVE_HIGH=0
```

---

### Microswitch — Door Sensor (GPIO 13)

**Detects door open/close. Used by box state machine.**

Two wiring options — set `DOOR_SENSOR_NC` in `platformio.ini` to match:

**Option A — NO wiring** (`-DDOOR_SENSOR_NC=0`, default):
| Microswitch Pin | Connect To |
|----------------|-----------|
| COM | ESP32 GPIO 13 |
| NO  | GND |
| NC  | Leave empty |

**Option B — NC wiring** (`-DDOOR_SENSOR_NC=1`, current):
| Microswitch Pin | Connect To |
|----------------|-----------|
| COM | ESP32 GPIO 13 |
| NC  | GND |
| NO  | Leave empty |

> Both options: door **CLOSED** = switch pressed = reads CLOSED. Logic is automatically inverted by firmware.
> Uses `INPUT_PULLUP` — no external resistor needed.
> Mount switch body on door frame, lever arm gets pressed when door closes.

---

### MAX98357A — I2S Audio Amplifier

**Drives speaker for audio feedback (parcel received, door locked, access granted etc.)**

| MAX98357A Pin | Connect To |
|--------------|-----------|
| VIN | 5V |
| GND | GND |
| BCLK | ESP32 GPIO 14 |
| LRC | ESP32 GPIO 27 |
| DIN | ESP32 GPIO 26 |
| GAIN | Leave floating (9dB default) |
| SD | Leave floating (always on) |
| SD+ | Speaker (+) |
| SD– | Speaker (–) |

> Use a **4Ω or 8Ω, 2–3W speaker** (40mm recommended).
> Power from ESP32 5V via breadboard power rail.

#### Audio Files (stored in LittleFS `/audio/`)

| File | Plays when |
|------|-----------|
| `received.mp3` | Parcel placed in box (weight detected) |
| `close_door.mp3` | Door left open for 30s |
| `locked.mp3` | Door closes with parcel — auto-locked |
| `unlocked.mp3` | Relay opens (remote command) |
| `access_granted.mp3` | Correct keypad PIN entered |
| `invalid_pin.mp3` | Wrong PIN entered |
| `parcel_removed.mp3` | Parcel removed from box |

Generate audio files: `python generate_audio.py`

---

### Power Rails — Use Breadboard

ESP32 has 1× 5V and 2× GND pins. Use a breadboard power rail to distribute:

```
ESP32 5V  ──► breadboard (+) rail ──► Relay VCC
                                  ──► MAX98357A VIN

ESP32 GND ──► breadboard (–) rail ──► Relay GND
                                  ──► MAX98357A GND
                                  ──► HX711 GND
                                  ──► Microswitch NO
                                  ──► 12V supply (–)  ← shared ground
```

---

### Complete Pin Assignment Table

Pins are grouped by device for clean sequential wiring. Each device occupies a consecutive block.

**LEFT SIDE** (top → bottom, USB at top):

| Physical pos | GPIO | Component | Signal |
|-------------|------|-----------|--------|
| 1 | 3V3 | Power | — |
| 2 | GND | Power | — |
| 3 | 15 | — | free |
| 4 | 2 | Onboard LED | Status |
| 5 | 4 | — | free |
| 6 | **16** | **Keypad** | Row 1 (RX2) |
| 7 | **17** | **Keypad** | Row 3 (TX2) |
| 8 | **5**  | **Keypad** | Row 2 (D5)  |
| 9 | **18** | **Keypad** | Row 4 (D18) |
| 10 | **19** | **Keypad** | Col 1 |
| 11 | **21** | **Keypad** | Col 2 |
| 12 | 3 (RX0) | Serial | — |
| 13 | 1 (TX0) | Serial | — |
| 14 | **22** | **Keypad** | Col 3 |
| 15 | **23** | **Keypad** | Col 4 |

**RIGHT SIDE** (top → bottom, USB at top):

| Physical pos | GPIO | Component | Signal |
|-------------|------|-----------|--------|
| 1 | VIN | Power (5V) | — |
| 2 | GND | Power | — |
| 3 | **13** | **Microswitch** | Door sensor |
| 4 | 12 | AVOID | strapping pin |
| 5 | **14** | **MAX98357A** | I2S BCLK |
| 6 | **27** | **MAX98357A** | I2S LRC |
| 7 | **26** | **MAX98357A** | I2S DIN |
| 8 | **25** | **Relay** | Solenoid lock |
| 9 | **33** | **HX711** | DOUT |
| 10 | **32** | **HX711** | SCK |
| 11–14 | 35,34,39,36 | — | input-only |
| 15 | EN | Reset | — |

---

### Pins to Avoid

These ESP32 pins have special functions and should not be used for general GPIO:

| GPIO | Reason |
|------|--------|
| 0    | Boot mode / strapping pin |
| 2    | Used for onboard LED |
| 6–11 | Connected to internal flash |
| 12   | Strapping pin (boot voltage) |
| 34–39 | Input only, no pull-up/down |

---

### Flash Partition Layout

| Partition | Offset     | Size    | Purpose              |
|-----------|-----------|---------|----------------------|
| nvs       | 0x9000    | 20 KB   | Non-volatile storage |
| otadata   | 0xE000    | 8 KB    | OTA metadata         |
| app0      | 0x10000   | 1.5 MB  | Firmware slot 0      |
| app1      | 0x190000  | 1.5 MB  | Firmware slot 1 (OTA)|
| littlefs  | 0x310000  | 960 KB  | Web files / data     |
