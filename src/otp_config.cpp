// OTP/PIN configuration persisted in NVS
#include "otp_config.h"
#include <Preferences.h>

namespace {
  Preferences prefs;
  const char* NS = "otp";
  String g_on;  // LED ON code
  String g_off; // LED OFF code

  // Offline OTP pool (RAM mirror)
  String g_pool[OTP_POOL_SIZE];
  int    g_poolCnt = 0;  // -1 = never initialised

  // Persist current pool state to NVS (prefs must already be open)
  void savePool(Preferences& p) {
    p.putInt("pool_cnt", g_poolCnt);
    for (int i = 0; i < OTP_POOL_SIZE; i++) {
      String key = String("pl") + i;
      p.putString(key.c_str(), (i < g_poolCnt) ? g_pool[i] : "");
    }
  }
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

    // Load offline pool (-1 = key absent = first run)
    g_poolCnt = prefs.getInt("pool_cnt", -1);
    if (g_poolCnt < 0) {
      // First run: generate a fresh pool after prefs.end()
      prefs.end();
      Serial.println(F("[OTP] Pool not found — generating initial offline pool"));
      generatePool();
    } else {
      for (int i = 0; i < OTP_POOL_SIZE; i++) {
        String key = String("pl") + i;
        g_pool[i] = (i < g_poolCnt) ? prefs.getString(key.c_str(), "") : "";
      }
      prefs.end();
      Serial.printf("[OTP] onCode=%s offCode=%s pool=%d/%d remaining\n",
                    g_on.c_str(), g_off.c_str(), g_poolCnt, OTP_POOL_SIZE);
    }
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

  // ── Offline OTP pool ─────────────────────────────────────────────────────

  void generatePool() {
    g_poolCnt = 0;
    for (int i = 0; i < OTP_POOL_SIZE; i++) {
      String code;
      // Keep generating until we get a value not already in the pool
      for (int attempt = 0; attempt < 200; attempt++) {
        uint32_t r = esp_random() % 9000 + 1000;  // always 4 digits 1000–9999
        code = String(r);
        bool dup = false;
        for (int j = 0; j < i; j++) { if (g_pool[j] == code) { dup = true; break; } }
        if (!dup) break;
      }
      g_pool[i] = code;
      g_poolCnt++;
    }
    if (prefs.begin(NS, /*readOnly=*/false)) {
      savePool(prefs);
      prefs.end();
    }
    Serial.printf("[OTP] Offline pool generated (%d codes)\n", g_poolCnt);
    for (int i = 0; i < g_poolCnt; i++)
      Serial.printf("  pool[%d] = %s\n", i, g_pool[i].c_str());
  }

  int poolCount() { return (g_poolCnt > 0) ? g_poolCnt : 0; }

  String poolCode(int idx) {
    if (idx < 0 || idx >= g_poolCnt) return "";
    return g_pool[idx];
  }

  bool matchPool(const String& pin) {
    for (int i = 0; i < g_poolCnt; i++) {
      if (g_pool[i].length() > 0 && g_pool[i] == pin) {
        Serial.printf("[OTP] Offline pool match: %s (index %d) — consumed. %d remaining.\n",
                      pin.c_str(), i, g_poolCnt - 1);
        // Shift remaining codes down (remove this slot)
        for (int j = i; j < g_poolCnt - 1; j++) g_pool[j] = g_pool[j+1];
        g_poolCnt--;
        g_pool[g_poolCnt] = "";
        // Persist
        if (prefs.begin(NS, /*readOnly=*/false)) { savePool(prefs); prefs.end(); }
        return true;
      }
    }
    return false;
  }

  String poolJson() {
    String s = "{\"codes\":[";
    for (int i = 0; i < g_poolCnt; i++) {
      if (i) s += ',';
      s += '"'; s += g_pool[i]; s += '"';
    }
    s += "],\"count\":";
    s += g_poolCnt;
    s += '}';
    return s;
  }
}

