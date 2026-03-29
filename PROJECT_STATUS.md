# Project Status

This file is the current source of truth for project progress and working context.

## Overview

This project is an ESP32-based courier delivery box controller with:

- Wi-Fi onboarding via captive portal
- MQTT over TLS to EMQX
- Browser UI from LittleFS
- Relay / lock control
- Door sensor monitoring
- HX711 weight sensing
- MP3 audio prompts
- Keypad PIN entry
- Offline OTP pool support

## Current Working State

The following are now working end to end:

- Wi-Fi onboarding
- MQTT over TLS
- Relay control
- Door sensor
- HX711 integration
- Courier access PIN display and auto-rotation
- Offline OTP pool generation
- Offline OTP pool display in `remote.html`
- Offline OTP regenerate through MQTT
- Offline OTP regenerate through HTTP fallback when `Device HTTP Base` is set
- Browser-side caching of the offline OTP pool
- Serial test commands to disconnect and reconnect the ESP32 from Wi-Fi

## Important Recent Changes

### Offline OTP

- Offline pool topic in use:
  - `esp32/otp/pool`
  - `esp32/otp/pool/regen`
- UI in `data/remote.html` now:
  - subscribes to the MQTT pool topic
  - supports HTTP fallback with `/otp/pool` and `/otp/pool/regen`
  - caches the latest received pool in browser localStorage

### Serial Network Test Commands

Added in `src/main.cpp`:

- `help`
- `status`
- `offline`
- `online`

Behavior:

- `offline` disconnects ESP32 Wi-Fi and pauses auto-reconnect
- `online` reconnects using saved Wi-Fi credentials

These commands are useful for testing the offline OTP flow.

## Current Hardware / Build Configuration

- Board: `esp32doit-devkit-v1`
- Relay pin: `GPIO 26`
- Door sensor pin: `GPIO 13`
- I2S audio pins: `GPIO 27, 14, 25`
- HX711 active: `SIMULATE_WEIGHT=0`
- Lock hardware active: `LOCK_HW_PRESENT=1`

## Active HTTP Endpoints

- `GET /status`
- `GET /relay/on`
- `GET /relay/off`
- `GET /relay/toggle`
- `GET /relay/state`
- `GET /hx`
- `GET /otp/get`
- `GET /otp/set?on=XXXX&off=YYYY`
- `GET /otp/pool`
- `GET /otp/pool/regen`

## Active MQTT Topics

- `esp32/led/cmd`
- `esp32/led/state`
- `esp32/relay/cmd`
- `esp32/relay/state`
- `esp32/relay/{n}/cmd`
- `esp32/relay/{n}/state`
- `esp32/hx711/weight`
- `esp32/otp/get`
- `esp32/otp/set`
- `esp32/otp/resp/<clientId>`
- `esp32/otp/on/state`
- `esp32/otp/pool`
- `esp32/otp/pool/regen`
- `esp32/box/door`
- `esp32/box/event`

## Known Notes

- The offline OTP acceptance path in keypad logic is intended when MQTT is unavailable.
- The keypad/offline OTP path still uses LED helper behavior and may be worth aligning more directly with relay/lock behavior.
- `remote.html` now works best when `Device HTTP Base` is configured, because that enables HTTP fallback for OTP refresh.

## Next Good Follow-Ups

- Update older markdown docs to match this file
- Add a live/cached label in the offline OTP UI
- Align keypad and offline OTP acceptance path with direct relay unlock behavior
