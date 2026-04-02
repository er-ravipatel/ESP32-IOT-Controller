// Provide your MQTT server configuration here (hardcoded)
#include "mqtt_config.h"

// Broker connection
const char* MQTT_HOST      = "raa4b1c2.ala.eu-central-1.emqxsl.com"; // CHANGE if using your own broker
const uint16_t MQTT_PORT   = 8883;                // 1883 (TCP) or 8883 (TLS - not covered here)
const char* MQTT_USER      = "ESP32-LOCK-VIK";                  // optional
const char* MQTT_PASS      = "lkj082A%SD524";                  // optional
// Leave empty to auto-generate a unique ID from the device MAC (e.g., esp32-<MAC>)
const char* MQTT_CLIENT_ID = "";

// Topics
const char* MQTT_TOPIC_CMD   = "esp32/led/cmd";   // publish ON/OFF/TOGGLE (or 1/0) to this topic
const char* MQTT_TOPIC_STATE = "esp32/led/state"; // device publishes retained state here
const char* MQTT_TOPIC_HX711 = "esp32/hx711/weight"; // device publishes JSON readings here
const char* MQTT_TOPIC_RELAY_CMD   = "esp32/relay/cmd";
const char* MQTT_TOPIC_RELAY_STATE = "esp32/relay/state";

// OTP via MQTT
const char* MQTT_TOPIC_OTP_GET        = "esp32/otp/get";
const char* MQTT_TOPIC_OTP_SET        = "esp32/otp/set";
const char* MQTT_TOPIC_OTP_RESP_BASE  = "esp32/otp/resp/"; // device will publish to <base><replySuffix>
