#include "audio_service.h"
#include <Arduino.h>
#include <LittleFS.h>
#include <AudioFileSourceLittleFS.h>
#include <AudioGeneratorMP3.h>
#include <AudioOutputI2S.h>

namespace {
  AudioGeneratorMP3*      g_mp3    = nullptr;
  AudioFileSourceLittleFS* g_file  = nullptr;
  AudioOutputI2S*         g_out   = nullptr;
  bool                    g_inited = false;

  void playFile(const char* path) {
    if (!g_inited) return;
    // Stop any currently playing audio
    if (g_mp3 && g_mp3->isRunning()) {
      g_mp3->stop();
    }
    if (g_file) { delete g_file; g_file = nullptr; }

    if (!LittleFS.exists(path)) {
      Serial.printf("[Audio] File not found: %s\n", path);
      return;
    }

    g_file = new AudioFileSourceLittleFS(path);
    g_mp3->begin(g_file, g_out);
    Serial.printf("[Audio] Playing: %s\n", path);
  }
}

namespace AudioService {
  void begin() {
    g_out = new AudioOutputI2S();
    g_out->SetPinout(I2S_BCLK_PIN, I2S_LRC_PIN, I2S_DOUT_PIN);
    g_out->SetGain(0.8f);  // 0.0–1.0 volume

    g_mp3 = new AudioGeneratorMP3();
    g_inited = true;
    Serial.println(F("[Audio] I2S audio service ready"));
  }

  void loop() {
    if (!g_inited) return;
    if (g_mp3 && g_mp3->isRunning()) {
      if (!g_mp3->loop()) {
        g_mp3->stop();
        if (g_file) { delete g_file; g_file = nullptr; }
      }
    }
  }

  bool isBusy() {
    return g_mp3 && g_mp3->isRunning();
  }

  void playParcelReceived() { playFile("/audio/received.mp3"); }     // reserved for future HX711
  void playCloseDoor()      { playFile("/audio/close_door.mp3"); }   // door left open reminder
  void playDoorLocked()     { playFile("/audio/locked.mp3"); }       // door closed → auto-locked
  void playUnlocked()       { playFile("/audio/unlocked.mp3"); }     // door opened
  void playAccessGranted()  { playFile("/audio/access_granted.mp3"); } // correct keypad PIN
  void playInvalidPin()     { playFile("/audio/invalid_pin.mp3"); }  // wrong PIN
  void playParcelRemoved()  { playFile("/audio/parcel_removed.mp3"); } // reserved for future HX711
}
