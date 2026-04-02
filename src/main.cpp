// Minimal: connect ESP32 to Wi‑Fi and drive LED
// ------------------------------------------------
// What this sketch does
// - Brings up a configuration portal (SoftAP + captive DNS) so users
//   can enter Wi‑Fi credentials on first boot.
// - Attempts to connect to saved Wi‑Fi credentials on boot.
// - Reflects connection status on the onboard LED (blink when offline).
// - Leaves the web server running so /setup.html and /localcontroller.html
//   are reachable over AP (when active) and STA (when connected).
//
// This file is intentionally minimal and well‑commented; no MQTT or other
// features are included to keep the flow easy to understand.
// ------------------------------------------------
#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include "wifi_config.h"
#include "portal.h"
#include "mqtt_min.h"
#include "hx711_service.h"
#include "relay.h"
#include "relays.h"
#include "keypad_service.h"
#include "otp_config.h"
#include "door_sensor.h"
#include "audio_service.h"
#include "box_state.h"

#ifndef LED_BUILTIN
#define LED_BUILTIN 2  // Fallback for common ESP32 dev boards
#endif

// LED polarity
// Some ESP32 boards wire the LED as active‑low. If your LED turns ON when you
// write LOW, set this to false.
static const bool LED_ACTIVE_HIGH = true;

// LED driver (tiny helper)
// Drives the onboard LED respecting the configured polarity flag above.
static inline void writeLed(bool on) {
  digitalWrite(LED_BUILTIN, (on ^ !LED_ACTIVE_HIGH) ? HIGH : LOW);
}

static bool connectWiFi(const String& ssid, const String& pass, uint32_t timeoutMs = 20000);

namespace {
  bool g_manualOffline = false;
  String g_serialLine;

  void printSerialHelp() {
    Serial.println(F("Serial commands:"));
    Serial.println(F("  help      - show available commands"));
    Serial.println(F("  status    - show Wi-Fi / MQTT status"));
    Serial.println(F("  offline   - disconnect ESP32 from Wi-Fi and pause auto-reconnect"));
    Serial.println(F("  online    - reconnect ESP32 using saved Wi-Fi credentials"));
  }

  void printNetStatus() {
    Serial.print(F("[Status] Wi-Fi="));
    Serial.print((WiFi.status() == WL_CONNECTED) ? F("connected") : F("disconnected"));
    Serial.print(F(" manualOffline="));
    Serial.print(g_manualOffline ? F("true") : F("false"));
    Serial.print(F(" portal="));
    Serial.print(Portal::running() ? F("on") : F("off"));
    Serial.print(F(" mqtt="));
    Serial.println(MqttMin::connected() ? F("connected") : F("disconnected"));
    if (WiFi.status() == WL_CONNECTED) {
      Serial.print(F("[Status] IP="));
      Serial.print(WiFi.localIP());
      Serial.print(F(" SSID="));
      Serial.println(WiFi.SSID());
    }
  }

  void disconnectWiFiFromSerial() {
    g_manualOffline = true;
    MDNS.end();
    WiFi.disconnect(false, false);
    delay(50);
    if (Portal::running()) {
      WiFi.mode(WIFI_AP);
    } else {
      WiFi.mode(WIFI_OFF);
    }
    Serial.println(F("[Serial] Wi-Fi disconnected. Auto-reconnect paused."));
    printNetStatus();
  }

  void reconnectWiFiFromSerial() {
    g_manualOffline = false;
    String ssid, pass;
    if (!WifiConfig::load(ssid, pass)) {
      Serial.println(F("[Serial] No saved Wi-Fi credentials found."));
      return;
    }
    Serial.println(F("[Serial] Reconnecting Wi-Fi..."));
    if (connectWiFi(ssid, pass, 15000)) {
      Serial.println(F("[Serial] Wi-Fi reconnected."));
    } else {
      Serial.println(F("[Serial] Wi-Fi reconnect failed."));
    }
    printNetStatus();
  }

  void handleSerialCommands() {
    while (Serial.available() > 0) {
      char c = (char)Serial.read();
      if (c == '\r') continue;
      if (c == '\n') {
        g_serialLine.trim();
        if (g_serialLine.equalsIgnoreCase("help")) {
          printSerialHelp();
        } else if (g_serialLine.equalsIgnoreCase("status")) {
          printNetStatus();
        } else if (g_serialLine.equalsIgnoreCase("offline") || g_serialLine.equalsIgnoreCase("disconnect")) {
          disconnectWiFiFromSerial();
        } else if (g_serialLine.equalsIgnoreCase("online") || g_serialLine.equalsIgnoreCase("reconnect")) {
          reconnectWiFiFromSerial();
        } else if (g_serialLine.length() > 0) {
          Serial.print(F("[Serial] Unknown command: "));
          Serial.println(g_serialLine);
          printSerialHelp();
        }
        g_serialLine = "";
      } else if (g_serialLine.length() < 63) {
        g_serialLine += c;
      }
    }
  }
}

// Wi‑Fi connect helper
// Tries to connect to the given SSID/PASS and waits up to timeoutMs.
// If the setup AP is already running, we keep it alive (AP+STA mode)
// so users can still access the portal while STA negotiates.
static bool connectWiFi(const String& ssid, const String& pass, uint32_t timeoutMs) {
  // Keep AP running if already active (AP or AP+STA)
  wifi_mode_t m = WiFi.getMode();
  if (m == WIFI_AP || m == WIFI_AP_STA) WiFi.mode(WIFI_AP_STA); else WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());
  Serial.printf("Connecting to '%s'", ssid.c_str());
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - start) < timeoutMs) {
    Serial.print('.');
    delay(500);
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.print("Connected. IP: ");
    Serial.println(WiFi.localIP());
    Serial.print("RSSI: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
    return true;
  }
  Serial.println("\nWi-Fi connect timed out.");
  return false;
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  writeLed(false);  // start off

  Serial.begin(115200);
  delay(50);
  Serial.println();
  Serial.println(F("ESP32 Wi-Fi + LED status"));
  printSerialHelp();
  // Start the setup portal
  // Brings up the SoftAP + captive DNS; users can join the AP and
  // visit /setup.html to scan and save Wi‑Fi credentials.
  Portal::begin(nullptr, nullptr);
  // Init minimal MQTT (non-blocking)
  MqttMin::begin();
  // Start HX711 (uses default pins 32:DOUT, 33:SCK; change via HX711_DOUT_PIN/HX711_SCK_PIN)
  HxService::begin();
  // Load OTP (PIN) config for keypad-driven actions
  OtpConfig::begin();
  // Start Relays: support up to 4 channels (pins via RELAY1_PIN..RELAY4_PIN)
  {
    const int pins[] = { RELAY1_PIN, RELAY2_PIN, RELAY3_PIN, RELAY4_PIN };
    Relays::begin(pins, sizeof(pins)/sizeof(pins[0]), (RELAY_ACTIVE_HIGH != 0));
    // Backward compatibility: initialize single-relay facade for channel 0 if present
    if (Relays::count() > 0) {
      Relay::begin(Relays::pin(0), Relays::activeHigh(0));
    } else {
      Relay::begin();
    }
  }
  // Start keypad (optional; safe if not connected)
  KeypadService::begin();
  // Door sensor (microswitch on DOOR_SENSOR_PIN, default GPIO 13)
  DoorSensor::begin();
  // I2S audio via MAX98357A
  AudioService::begin();
  // Box state machine (parcel detection + auto-lock + audio + MQTT events)
  BoxState::begin();
  // Factory reset via long-press of BOOT button (GPIO0, 5s)
  // Try saved credentials; if none or connect fails, keep the portal up
  String ssid, pass;
  if (WifiConfig::load(ssid, pass)) {
    if (!connectWiFi(ssid, pass)) {
      Serial.println(F("Starting config portal (failed to connect)"));
      /* portal running */ (void)0;
    }
  } else {
    Serial.println(F("No saved Wi‑Fi. Starting config portal."));
    /* portal running */ (void)0;
  }
}

void loop() {
  static uint32_t lastAttempt = 0;
  static bool mdnsStarted = false;
  handleSerialCommands();
  // Bring up mDNS hostname on STA once connected
  if (WiFi.status() == WL_CONNECTED && !mdnsStarted) {
    uint64_t mac = ESP.getEfuseMac();
    char host[32];
    snprintf(host, sizeof(host), "esp32-%02x%02x%02x%02x%02x%02x",
             (uint8_t)(mac >> 40), (uint8_t)(mac >> 32), (uint8_t)(mac >> 24),
             (uint8_t)(mac >> 16), (uint8_t)(mac >> 8),  (uint8_t)(mac >> 0));
    if (MDNS.begin(host)) {
      MDNS.addService("http", "tcp", 80);
      Serial.print(F("mDNS: hostname http://")); Serial.print(host); Serial.println(F(".local"));
      mdnsStarted = true;
    } else {
      Serial.println(F("mDNS: start failed"));
    }
  }
  if (WiFi.status() != WL_CONNECTED && mdnsStarted) {
    MDNS.end();
    mdnsStarted = false;
  }

  // Background: reconnect every 5s if STA is down.
  // We allow reconnect even while the portal AP is active — connectWiFi() preserves AP+STA mode.
  if (!g_manualOffline && WiFi.status() != WL_CONNECTED) {
    uint32_t now = millis();
    if (now - lastAttempt > 5000) {
      Serial.println(F("Reconnecting to Wi-Fi..."));
      String ssid, pass;
      if (WifiConfig::load(ssid, pass))
        connectWiFi(ssid, pass, 8000);
      lastAttempt = now;
    }
  }

  // Service the portal and apply credentials when the user saves them
  if (Portal::running()) {
    Portal::loop();
    if (Portal::hasNewCredentials()) {
      String ssid, pass;
      if (WifiConfig::load(ssid, pass)) {
        Serial.println(F("Credentials saved. Trying to connect..."));
        if (connectWiFi(ssid, pass, 15000)) {
          Serial.println(F("Connected. Portal remains active."));
        } else {
          Serial.println(F("Connect failed. Portal stays open."));
        }
      }
    }
  }

  // LED: blink while not connected
  static bool blinkState = false;              // remembers current LED state while blinking
  static uint32_t lastToggle = 0;              // last toggle time
  const uint32_t BLINK_INTERVAL_MS = 167;      // ~3 blinks per second (3 Hz)

  if (WiFi.status() == WL_CONNECTED) {
    // Connected: ensure LED is off (stop any residual blink state)
    if (blinkState) { blinkState = false; writeLed(false); }
  } else {
    // Not connected: blink at ~3 Hz (toggle about every 167 ms)
    uint32_t now = millis();
    if (now - lastToggle >= BLINK_INTERVAL_MS) {
      blinkState = !blinkState;
      writeLed(blinkState);
      lastToggle = now;
    }
  }

  // MQTT worker (non-blocking, attempts only after Wi-Fi is up)
  MqttMin::loop();
  // Relay auto-off timers (5s pulse)
  Relay::loop();
  Relays::loop();
  // HX711 sampler and publisher
  HxService::loop();
  // Keypad scanner
  KeypadService::loop();
  // Door sensor debounce
  DoorSensor::loop();
  // Box state machine — combines door + weight + auto-lock + audio + MQTT
  BoxState::loop();
  // I2S audio playback driver
  AudioService::loop();

  // Small idle delay to keep the loop yielding
  delay(10);
}







