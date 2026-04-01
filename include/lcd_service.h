#pragma once
#include <Arduino.h>

#ifndef LCD_SDA_PIN
#define LCD_SDA_PIN 15
#endif
#ifndef LCD_SCL_PIN
#define LCD_SCL_PIN 4
#endif
#ifndef LCD_I2C_ADDR
#define LCD_I2C_ADDR 0x27
#endif

namespace LcdService {
  void begin();
  void loop();   // handles timed messages and idle rotation

  // Boot / connection messages
  void showBooting();
  void showConnectingWifi();
  void showWifiConnected();
  void showNoInternet();
  void showMqttConnected();
  void showMqttOffline();

  // Event messages (timed — return to idle after duration)
  void showPinEntry(const char* digits);   // live keypad input
  void showPleaseWait();                   // buffer cleared
  void showAccessGranted();
  void showDoorUnlocked();
  void showAutoLocked();
  void showManualLocked();
  void showDoorOpened();
  void showDoorClosed();
  void showOtpDisplay(const char* digits); // from remote.html
  void showWifiLost();
  void showMqttLost();
}
