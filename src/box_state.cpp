#include "box_state.h"
#include "door_sensor.h"
#include "hx711_service.h"
#include "audio_service.h"
#include "relay.h"
#include "mqtt_min.h"
#include <Arduino.h>

namespace {
  BoxState::State g_state = BoxState::IDLE;

  // Weight debounce: weight must be above threshold for this long before acting
  const uint32_t kWeightDebounceMs = 2000;
  uint32_t g_weightAboveAt  = 0;   // millis when weight first crossed threshold
  uint32_t g_weightBelowAt  = 0;   // millis when weight first dropped below threshold
  bool     g_parcelConfirmed = false;

  // Close-door reminder timer
  uint32_t g_doorOpenAt    = 0;
  uint32_t g_lastReminderAt = 0;
  const uint32_t kReminderMs = (uint32_t)BOX_CLOSE_REMINDER_S * 1000UL;

  // ── MQTT helpers ──────────────────────────────────────────────
  void publishDoor(bool open) {
    if (!MqttMin::connected()) return;
    String p = open ? "{\"open\":true}" : "{\"open\":false}";
    MqttMin::publish("esp32/box/door", p.c_str(), /*retained=*/true);
  }

  void publishParcel(bool present, float weight) {
    if (!MqttMin::connected()) return;
    String p = "{\"present\":";
    p += present ? "true" : "false";
    p += ",\"weight\":";
    p += String(weight, 1);
    p += "}";
    MqttMin::publish("esp32/box/parcel", p.c_str(), /*retained=*/true);
  }

  void publishEvent(const char* type) {
    if (!MqttMin::connected()) return;
    String p = "{\"type\":\"";
    p += type;
    p += "\"}";
    MqttMin::publish("esp32/box/event", p.c_str(), /*retained=*/false);
    Serial.printf("[BoxState] Event: %s\n", type);
  }

  // ── Weight helper ─────────────────────────────────────────────
  float currentWeight() {
    float units; int32_t raw; uint32_t age;
    HxService::get(units, raw, age);
    return (age < 3000) ? units : 0.0f;  // ignore stale readings
  }

  bool weightAboveThreshold() {
    return currentWeight() >= BOX_PARCEL_THRESHOLD_G;
  }
}

namespace BoxState {

  void begin() {
    g_state = IDLE;
    g_parcelConfirmed = false;
    g_weightAboveAt   = 0;
    g_weightBelowAt   = 0;
    g_doorOpenAt      = 0;
    g_lastReminderAt  = 0;
    Serial.println(F("[BoxState] State machine started"));
  }

  void loop() {
    uint32_t now = millis();
    bool doorOpen   = DoorSensor::isOpen();
    bool justOpened = DoorSensor::justOpened();
    bool justClosed = DoorSensor::justClosed();
    float weight    = currentWeight();
    bool heavy      = (weight >= BOX_PARCEL_THRESHOLD_G);

    // ── Track weight debounce ────────────────────────────────────
    if (heavy) {
      g_weightBelowAt = 0;
      if (!g_weightAboveAt) g_weightAboveAt = now;
    } else {
      g_weightAboveAt = 0;
      if (!g_weightBelowAt) g_weightBelowAt = now;
    }

    bool parcelJustConfirmed = false;
    bool parcelJustRemoved   = false;

    if (heavy && g_weightAboveAt && (now - g_weightAboveAt >= kWeightDebounceMs) && !g_parcelConfirmed) {
      g_parcelConfirmed    = true;
      parcelJustConfirmed  = true;
    }
    if (!heavy && g_weightBelowAt && (now - g_weightBelowAt >= kWeightDebounceMs) && g_parcelConfirmed) {
      g_parcelConfirmed  = false;
      parcelJustRemoved  = true;
    }

    // ── Publish door state on change ─────────────────────────────
    if (justOpened) publishDoor(true);
    if (justClosed) publishDoor(false);

    // ── State machine ─────────────────────────────────────────────
    switch (g_state) {

      // ── IDLE: door closed, no parcel ──────────────────────────
      case IDLE:
        if (justOpened) {
          g_state = DOOR_OPEN;
          g_doorOpenAt = now;
          g_lastReminderAt = 0;
          publishEvent("door_opened");
          Serial.println(F("[BoxState] → DOOR_OPEN"));
        }
        break;

      // ── DOOR_OPEN: door open, waiting for parcel ───────────────
      case DOOR_OPEN:
        if (justClosed) {
          // Closed with no parcel — back to idle
          g_state = IDLE;
          publishEvent("door_closed_empty");
          Serial.println(F("[BoxState] → IDLE (closed empty)"));
          break;
        }
        if (parcelJustConfirmed) {
          // Parcel placed while door is open
          g_state = PARCEL_IN_OPEN;
          publishParcel(true, weight);
          publishEvent("parcel_received");
          AudioService::playParcelReceived();
          Serial.println(F("[BoxState] → PARCEL_IN_OPEN"));
          break;
        }
        // Close-door reminder (no parcel, door left open too long)
        if (g_doorOpenAt && (now - g_doorOpenAt >= kReminderMs)) {
          if (!g_lastReminderAt || (now - g_lastReminderAt >= kReminderMs)) {
            if (!AudioService::isBusy()) {
              AudioService::playCloseDoor();
              publishEvent("door_left_open");
            }
            g_lastReminderAt = now;
          }
        }
        break;

      // ── PARCEL_IN_OPEN: parcel inside, door still open ─────────
      case PARCEL_IN_OPEN:
        if (parcelJustRemoved) {
          // Courier took parcel back — go back to door-open
          g_state = DOOR_OPEN;
          publishParcel(false, 0);
          publishEvent("parcel_removed");
          AudioService::playParcelRemoved();
          Serial.println(F("[BoxState] → DOOR_OPEN (parcel removed)"));
          break;
        }
        if (justClosed) {
          // Door closed with parcel inside → auto-lock
          g_state = PARCEL_SECURED;
          publishEvent("parcel_secured");
          publishParcel(true, weight);

          // Auto-lock: engage relay
          Relay::set(false);
          if (MqttMin::connected()) {
            MqttMin::publish("esp32/relay/state", "{\"on\":false}", true);
            MqttMin::publish("esp32/relay/1/state", "{\"on\":false}", true);
          }

          AudioService::playDoorLocked();
          Serial.println(F("[BoxState] → PARCEL_SECURED (auto-locked)"));
          break;
        }
        // Door still open with parcel — periodic reminder
        if (!g_lastReminderAt) g_lastReminderAt = now;
        if (now - g_lastReminderAt >= kReminderMs) {
          if (!AudioService::isBusy()) {
            AudioService::playCloseDoor();
            publishEvent("door_left_open_with_parcel");
          }
          g_lastReminderAt = now;
        }
        break;

      // ── PARCEL_SECURED: door closed, parcel inside ─────────────
      case PARCEL_SECURED:
        if (parcelJustRemoved) {
          // Owner retrieved parcel
          g_state = IDLE;
          publishParcel(false, 0);
          publishEvent("parcel_retrieved");
          Serial.println(F("[BoxState] → IDLE (parcel retrieved)"));
          break;
        }
        if (justOpened) {
          // Door opened while parcel still inside (owner opening)
          g_state = DOOR_OPEN;
          g_doorOpenAt = now;
          g_lastReminderAt = 0;
          publishEvent("door_opened_with_parcel");
          Serial.println(F("[BoxState] → DOOR_OPEN (parcel still inside)"));
        }
        break;
    }
  }

  State current() { return g_state; }

  const char* stateName() {
    switch (g_state) {
      case IDLE:             return "idle";
      case DOOR_OPEN:        return "door_open";
      case PARCEL_IN_OPEN:   return "parcel_in_open";
      case PARCEL_SECURED:   return "parcel_secured";
      default:               return "unknown";
    }
  }
}
