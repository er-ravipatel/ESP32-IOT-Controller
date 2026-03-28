#pragma once
#include <Arduino.h>

// Microswitch door sensor
// Wiring: GPIO pin → microswitch → GND (INPUT_PULLUP)
// Door CLOSED = GPIO LOW  (switch pressed)
// Door OPEN   = GPIO HIGH (switch released)

#ifndef DOOR_SENSOR_PIN
#define DOOR_SENSOR_PIN 13
#endif

namespace DoorSensor {
  void begin(uint8_t pin = DOOR_SENSOR_PIN);
  void loop();
  bool isOpen();    // true = door open
  bool isClosed();  // true = door closed
  // Returns true the moment door transitions open→closed or closed→open
  bool justOpened();
  bool justClosed();
}
