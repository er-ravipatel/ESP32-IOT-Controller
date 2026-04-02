// Simple OTP/PIN configuration stored in NVS
#pragma once

#include <Arduino.h>

#define OTP_POOL_SIZE 6   // number of offline one-time codes

namespace OtpConfig {
  // Initialize storage and load current values from NVS (defaults applied if missing)
  void begin();

  // Getters (cached in RAM; cheap)
  const String& onCode();   // PIN to turn LED ON
  const String& offCode();  // PIN to turn LED OFF

  // Setters (persist to NVS and update RAM). Empty strings allowed to disable.
  bool setOn(const String& code);
  bool setOff(const String& code);

  // Offline OTP pool — single-use codes that work when MQTT is unreachable
  void   generatePool();              // generate OTP_POOL_SIZE fresh codes, save to NVS
  int    poolCount();                 // number of remaining unused codes
  String poolCode(int idx);           // get code at index 0..poolCount()-1 (read-only)
  bool   matchPool(const String& pin); // check pin against pool; consumes matching code
  String poolJson();                  // {"codes":[...],"count":N} for MQTT / HTTP
}

