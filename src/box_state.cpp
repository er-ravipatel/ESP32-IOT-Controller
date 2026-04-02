#include "box_state.h"
#include "door_sensor.h"
#include "audio_service.h"
#include "relay.h"
#include "mqtt_min.h"
#include <Arduino.h>

namespace {
  BoxState::State g_state = BoxState::IDLE;

  // Close-door reminder timer
  uint32_t g_doorOpenAt    = 0;
  uint32_t g_lastReminderAt = 0;
  const uint32_t kReminderMs = (uint32_t)BOX_CLOSE_REMINDER_S * 1000UL;

  void publishDoor(bool open) {
    if (!MqttMin::connected()) return;
    String p = open ? "{\"open\":true}" : "{\"open\":false}";
    MqttMin::publish("esp32/box/door", p.c_str(), true);
  }

  void publishEvent(const char* type) {
    if (!MqttMin::connected()) return;
    String p = "{\"type\":\""; p += type; p += "\"}";
    MqttMin::publish("esp32/box/event", p.c_str(), false);
    Serial.printf("[BoxState] Event: %s\n", type);
  }
}

namespace BoxState {

  void begin() {
    g_state = IDLE;
    g_doorOpenAt     = 0;
    g_lastReminderAt = 0;
    Serial.println(F("[BoxState] State machine started"));
  }

  void loop() {
    uint32_t now      = millis();
    bool justOpened   = DoorSensor::justOpened();
    bool justClosed   = DoorSensor::justClosed();
    bool doorOpen     = DoorSensor::isOpen();

    if (justOpened) publishDoor(true);
    if (justClosed) publishDoor(false);

    switch (g_state) {

      // ── IDLE: door closed ─────────────────────────────────────
      case IDLE:
        if (justOpened) {
          g_state = DOOR_OPEN;
          g_doorOpenAt     = now;
          g_lastReminderAt = 0;
          publishEvent("door_opened");
          AudioService::playUnlocked();

          Serial.println(F("[BoxState] → DOOR_OPEN"));
        }
        break;

      // ── DOOR_OPEN: door open, waiting to close ────────────────
      case DOOR_OPEN:
        if (justClosed) {
          g_state = DOOR_CLOSED;
          // Auto-lock: engage relay
          Relay::set(false);
          if (MqttMin::connected()) {
            MqttMin::publish("esp32/relay/state",   "{\"on\":false}", true);
            MqttMin::publish("esp32/relay/1/state", "{\"on\":false}", true);
          }
          publishEvent("door_closed_locked");
          AudioService::playDoorLocked();

          Serial.println(F("[BoxState] → DOOR_CLOSED (auto-locked)"));
          break;
        }
        // Reminder: door left open too long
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

      // ── DOOR_CLOSED: locked, waiting for owner to open ───────
      case DOOR_CLOSED:
        if (justOpened) {
          g_state = DOOR_OPEN;
          g_doorOpenAt     = now;
          g_lastReminderAt = 0;
          publishEvent("door_opened");
          Serial.println(F("[BoxState] → DOOR_OPEN"));
        }
        break;
    }
  }

  State current() { return g_state; }

  const char* stateName() {
    switch (g_state) {
      case IDLE:        return "idle";
      case DOOR_OPEN:   return "door_open";
      case DOOR_CLOSED: return "door_closed";
      default:          return "unknown";
    }
  }
}
