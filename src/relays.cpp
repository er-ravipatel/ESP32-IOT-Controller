// Multiple Relay control implementation
#include "relays.h"
#include "mqtt_min.h"
#include <Arduino.h>

#ifndef RELAY_PULSE_MS
#define RELAY_PULSE_MS 5000UL   // auto-off after 5 seconds
#endif

namespace {
  constexpr size_t kMaxRelays = 8;
  int      g_pins[kMaxRelays];
  bool     g_activeHigh[kMaxRelays];
  bool     g_state[kMaxRelays];
  uint32_t g_onAt[kMaxRelays];   // millis() when each relay turned on; 0 = not timing
  size_t   g_count = 0;

  inline void writeRelay(size_t idx, bool on) {
    if (idx >= g_count) return;
    digitalWrite(g_pins[idx], (on ^ !g_activeHigh[idx]) ? HIGH : LOW);
  }
}

namespace Relays {
  void begin(const int* pins, size_t n, bool activeHigh) {
    g_count = 0;
    for (size_t i = 0; i < n && g_count < kMaxRelays; ++i) {
      int p = pins[i];
      if (p < 0) continue;
      g_pins[g_count] = p;
      g_activeHigh[g_count] = activeHigh;
      g_state[g_count] = false;
      g_onAt[g_count]  = 0;
      pinMode(p, OUTPUT);
      writeRelay(g_count, false);
      ++g_count;
    }
  }

  void loop() {
    uint32_t now = millis();
    for (size_t i = 0; i < g_count; i++) {
      if (g_onAt[i] && g_state[i] && (now - g_onAt[i]) >= RELAY_PULSE_MS) {
        g_onAt[i]  = 0;
        g_state[i] = false;
        writeRelay(i, false);
        Serial.printf("[Relays] ch%u auto-off after pulse (silent)\n", (unsigned)i + 1);
        if (MqttMin::connected()) {
          String topic = String("esp32/relay/") + (unsigned)(i + 1) + "/state";
          MqttMin::publish(topic.c_str(), "{\"on\":false}", true);
        }
      }
    }
  }

  size_t count() { return g_count; }

  void set(size_t index, bool on) {
    if (index >= g_count) return;
    bool prev = g_state[index];
    g_state[index] = on;
    writeRelay(index, on);
    if (on && !prev) {
      g_onAt[index] = millis();   // start 5s countdown
      Serial.printf("[Relays] ch%u ON — auto-off in %lus\n",
                    (unsigned)index + 1, RELAY_PULSE_MS / 1000UL);
    } else if (!on) {
      g_onAt[index] = 0;          // cancel timer
    }
  }

  bool get(size_t index) { return (index < g_count) ? g_state[index] : false; }
  void toggle(size_t index) { set(index, !get(index)); }
  int  pin(size_t index) { return (index < g_count) ? g_pins[index] : -1; }
  bool activeHigh(size_t index) { return (index < g_count) ? g_activeHigh[index] : (RELAY_ACTIVE_HIGH != 0); }
}

