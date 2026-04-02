#pragma once
#include <Arduino.h>

// Box state machine — uses door sensor (microswitch) only.
// Controls relay auto-lock, audio cues, and MQTT notifications.
// HX711 weight sensor not required — can be added later.

#ifndef BOX_CLOSE_REMINDER_S
#define BOX_CLOSE_REMINDER_S 30
#endif

namespace BoxState {
  enum State {
    IDLE,         // initial state (same as DOOR_CLOSED)
    DOOR_OPEN,    // door is open
    DOOR_CLOSED,  // door is closed and locked
  };

  void begin();
  void loop();
  State current();
  const char* stateName();
}
