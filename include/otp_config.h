// Simple OTP/PIN configuration stored in NVS
#pragma once

#include <Arduino.h>

namespace OtpConfig {
  // Initialize storage and load current values from NVS (defaults applied if missing)
  void begin();

  // Getters (cached in RAM; cheap)
  const String& onCode();   // PIN to turn LED ON
  const String& offCode();  // PIN to turn LED OFF

  // Setters (persist to NVS and update RAM). Empty strings allowed to disable.
  bool setOn(const String& code);
  bool setOff(const String& code);
}

