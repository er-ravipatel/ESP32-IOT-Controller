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
    g_on  = prefs.getString("on",  String("5599"));
    g_off = prefs.getString("off", String("9955"));
    prefs.end();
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

