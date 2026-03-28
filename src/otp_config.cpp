// OTP/PIN configuration persisted in NVS
#include "otp_config.h"
#include <Preferences.h>

namespace {
  Preferences prefs;
  const char* NS = "otp";
  String g_on;  // LED ON code
  String g_off; // LED OFF code
}

namespace OtpConfig {
  void begin() {
    if (!prefs.begin(NS, /*readOnly=*/false)) return;
    // Version key ensures defaults are re-applied if firmware resets them
    // Bump "ver" value to force a reset of PINs to defaults
    uint8_t ver = prefs.getUChar("ver", 0);
    if (ver < 2) {
      // Reset to factory defaults
      prefs.putString("on",  "5599");
      prefs.putString("off", "9955");
      prefs.putUChar("ver", 2);
      Serial.println(F("[OTP] Factory reset — PINs restored to defaults"));
    }
    g_on  = prefs.getString("on",  "5599");
    g_off = prefs.getString("off", "9955");
    prefs.end();
    Serial.printf("[OTP] onCode=%s offCode=%s\n", g_on.c_str(), g_off.c_str());
  }

  const String& onCode()  { return g_on; }
  const String& offCode() { return g_off; }

  bool setOn(const String& code) {
    if (!prefs.begin(NS, /*readOnly=*/false)) return false;
    bool ok = prefs.putString("on", code) >= 0;
    prefs.end();
    if (ok) g_on = code; return ok;
  }
  bool setOff(const String& code) {
    if (!prefs.begin(NS, /*readOnly=*/false)) return false;
    bool ok = prefs.putString("off", code) >= 0;
    prefs.end();
    if (ok) g_off = code; return ok;
  }
}

