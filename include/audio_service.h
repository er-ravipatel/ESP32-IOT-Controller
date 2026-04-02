#pragma once
#include <Arduino.h>

// I2S audio service — plays MP3 files from LittleFS via MAX98357A
// Pins (override via build flags):
//   I2S_BCLK_PIN  = 27
//   I2S_LRC_PIN   = 14
//   I2S_DOUT_PIN  = 25

#ifndef I2S_BCLK_PIN
#define I2S_BCLK_PIN 27
#endif
#ifndef I2S_LRC_PIN
#define I2S_LRC_PIN 14
#endif
#ifndef I2S_DOUT_PIN
#define I2S_DOUT_PIN 25
#endif

namespace AudioService {
  void begin();
  void loop();  // call from main loop — drives playback

  // Audio clips
  void playParcelReceived();   // "Parcel received, please close the door"
  void playCloseDoor();        // "Please close and lock the door"
  void playDoorLocked();       // "Thank you. Door is now locked."
  void playUnlocked();         // "Lock opened"
  void playAccessGranted();    // "Access granted"
  void playInvalidPin();       // "Invalid PIN"
  void playParcelRemoved();    // "Parcel removed"

  bool isBusy();               // true while audio is playing

  void queueDigits(const String& digits);  // queue digits 0-9 to play sequentially
}
