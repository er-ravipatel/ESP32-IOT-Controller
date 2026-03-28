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
    // Read initial state (LOW = closed, HIGH = open)
    g_open = (digitalRead(g_pin) == HIGH);
    g_rawLast = g_open;
    g_justOpened = false;
    g_justClosed = false;
  }

  void loop() {
    g_justOpened = false;
    g_justClosed = false;

    bool raw = (digitalRead(g_pin) == HIGH); // HIGH = open
    uint32_t now = millis();

    if (raw != g_rawLast) {
      g_rawLast = raw;
      g_rawChangeAt = now;
    }

    // Only accept change after debounce period
    if ((now - g_rawChangeAt) >= kDebounceMs && raw != g_open) {
      bool prev = g_open;
      g_open = raw;
      if (g_open && !prev)  g_justOpened = true;
      if (!g_open && prev)  g_justClosed = true;
    }
  }

  bool isOpen()     { return g_open; }
  bool isClosed()   { return !g_open; }
  bool justOpened() { return g_justOpened; }
  bool justClosed() { return g_justClosed; }
}
