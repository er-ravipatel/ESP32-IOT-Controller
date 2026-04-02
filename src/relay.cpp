// Minimal Relay control implementation
#include "relay.h"
#include "audio_service.h"
#include "mqtt_min.h"
#include <Arduino.h>

#ifndef RELAY_PULSE_MS
#define RELAY_PULSE_MS 5000UL   // auto-off after 5 seconds
#endif

namespace {
  int  g_pin = RELAY_PIN;
  bool g_activeHigh = (RELAY_ACTIVE_HIGH != 0);
  bool g_state = false;
  uint32_t g_onAt = 0;  // millis() when relay turned on; 0 = not timing

  inline void writeRelay(bool on) {
    digitalWrite(g_pin, (on ^ !g_activeHigh) ? HIGH : LOW);
  }
}

namespace Relay {
  void begin(int pin, bool activeHigh) {
    g_pin = pin; g_activeHigh = activeHigh; g_state = false; g_onAt = 0;
    pinMode(g_pin, OUTPUT);
    writeRelay(false);
  }

  void set(bool on) {
    bool prev = g_state;
    g_state = on;
    writeRelay(on);
    if (on && !prev) {
      g_onAt = millis();              // start 5s countdown
      AudioService::playUnlocked();
      Serial.printf("[Relay] ON — auto-off in %lus\n", RELAY_PULSE_MS / 1000UL);
    } else if (!on && prev) {
      g_onAt = 0;                     // cancel timer
      AudioService::playDoorLocked();
      Serial.println(F("[Relay] OFF"));
    }
  }

  void loop() {
    if (g_onAt && g_state && (millis() - g_onAt) >= RELAY_PULSE_MS) {
      g_onAt = 0;
      g_state = false;
      writeRelay(false);
      Serial.println(F("[Relay] Auto-off after pulse"));

      if (MqttMin::connected()) {
        MqttMin::publish("esp32/relay/state",   "{\"on\":false}", true);
        MqttMin::publish("esp32/relay/1/state", "{\"on\":false}", true);
      }
    }
  }

  bool get() { return g_state; }
  void toggle() { set(!get()); }
  int  pin() { return g_pin; }
  bool activeHigh() { return g_activeHigh; }
}

