#include "door_sensor.h"

namespace {
  uint8_t  g_pin        = DOOR_SENSOR_PIN;
  bool     g_open       = false;  // current debounced state
  bool     g_justOpened = false;
  bool     g_justClosed = false;

  // Debounce
  const uint32_t kDebounceMs = 50;
  bool     g_rawLast    = false;
  uint32_t g_rawChangeAt = 0;
}

namespace DoorSensor {
  void begin(uint8_t pin) {
    g_pin = pin;
    pinMode(g_pin, INPUT_PULLUP);
    // Wiring mode:
    //   NO wiring (default): COM→GPIO, NO→GND  — pressed=LOW=closed, released=HIGH=open
    //   NC wiring (flag):    COM→GPIO, NC→GND  — pressed=HIGH=open,  released=LOW=closed
#ifndef DOOR_SENSOR_NC
#define DOOR_SENSOR_NC 0
#endif
    // Read initial state
    bool pinHigh = (digitalRead(g_pin) == HIGH);
    g_open = DOOR_SENSOR_NC ? !pinHigh : pinHigh;  // NC inverts logic
    g_rawLast = g_open;
    g_justOpened = false;
    g_justClosed = false;
    Serial.printf("[DoorSensor] GPIO%d init=%s (%s) [wiring=%s]\n",
                  g_pin,
                  pinHigh ? "HIGH" : "LOW",
                  g_open ? "OPEN" : "CLOSED",
                  DOOR_SENSOR_NC ? "NC" : "NO");
  }

  void loop() {
    g_justOpened = false;
    g_justClosed = false;

    bool pinHigh = (digitalRead(g_pin) == HIGH);
    bool raw = DOOR_SENSOR_NC ? !pinHigh : pinHigh;  // NC inverts: LOW=open, HIGH=closed
    uint32_t now = millis();

    if (raw != g_rawLast) {
      Serial.printf("[DoorSensor] GPIO%d raw=%s (debouncing...)\n",
                    g_pin, raw ? "OPEN" : "CLOSED");
      g_rawLast = raw;
      g_rawChangeAt = now;
    }

    // Only accept change after debounce period
    if ((now - g_rawChangeAt) >= kDebounceMs && raw != g_open) {
      bool prev = g_open;
      g_open = raw;
      if (g_open && !prev)  { g_justOpened = true; Serial.printf("[DoorSensor] DOOR OPENED (GPIO%d)\n", g_pin); }
      if (!g_open && prev)  { g_justClosed = true; Serial.printf("[DoorSensor] DOOR CLOSED (GPIO%d)\n", g_pin); }
    }
  }

  bool isOpen()     { return g_open; }
  bool isClosed()   { return !g_open; }
  bool justOpened() { return g_justOpened; }
  bool justClosed() { return g_justClosed; }
}
