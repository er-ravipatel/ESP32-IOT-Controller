# Wiring Guide

## Project: Courier Delivery Box Lock Controller

This ESP32 controls a solenoid lock on a courier delivery box. The relay (GPIO 26) drives the solenoid. A weight sensor (HX711) detects parcel presence. A 4x4 keypad allows PIN-based local entry.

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

| Keypad | ESP32 GPIO |
|--------|-----------|
| Row 1  | 15        |
| Row 2  | 4         |
| Row 3  | 5         |
| Row 4  | 18        |
| Col 1  | 19        |
| Col 2  | 21        |
| Col 3  | 22        |
| Col 4  | 23        |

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
  -DKEYPAD_ROW_PINS="{15,4,5,18}"
  -DKEYPAD_COL_PINS="{19,21,22,23}"
```

---

### Relay Module → Solenoid Lock (WIRED)

**Relay 1 (GPIO 26) is wired and controls the solenoid lock.**

#### ESP32 → Relay Module

| ESP32 Pin | Relay Module Pin |
|-----------|-----------------|
| GPIO 26   | IN (signal)     |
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
| Relay 1       | 26        | Wired (solenoid lock) |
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
