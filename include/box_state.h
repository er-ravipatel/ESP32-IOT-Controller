#pragma once
#include <Arduino.h>

// Box state machine — combines HX711 + door sensor to manage
// parcel detection, auto-lock, audio cues, and MQTT notifications.

// Weight threshold in grams to consider a parcel present
#ifndef BOX_PARCEL_THRESHOLD_G
#define BOX_PARCEL_THRESHOLD_G 25.0f
#endif

// Seconds before "close the door" reminder plays
#ifndef BOX_CLOSE_REMINDER_S
#define BOX_CLOSE_REMINDER_S 30
#endif

namespace BoxState {
  // States
  enum State {
    IDLE,               // door closed, no parcel
    DOOR_OPEN,          // door open, no parcel yet
    PARCEL_IN_OPEN,     // door open, parcel detected
    PARCEL_SECURED,     // door closed, parcel inside
  };

  void begin();
  void loop();   // call from main loop every cycle

  State current();
  const char* stateName();  // human readable for debug/MQTT
}
