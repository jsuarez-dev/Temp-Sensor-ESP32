/*
 * Non-secret user configuration.
 *
 * Credentials (WiFi SSID/password, MQTT broker URI/username/password)
 * live in secrets.h, which is gitignored. To set them up, copy
 * secrets.example.h to secrets.h and fill in your values.
 */
#pragma once

#include "secrets.h" // provides WIFI_SSID, WIFI_PASSWORD, MQTT_BROKER_URI, MQTT_USERNAME, MQTT_PASSWORD

// Temperatures are published to "<MQTT_BASE_TOPIC>/<sensor_index>",
// e.g. "home/esp32/temperature/0" with payload "23.44" (degrees C).
// The client connects using MQTT protocol version 5, plain TCP (no TLS).
#define MQTT_BASE_TOPIC    "home/esp32/temperature"
#define MQTT_PUBLISH_QOS   1

// Status LED on GPIO 2 (onboard):
//   1 = enabled (solid = no WiFi; 0.5s on/off = WiFi only; 1s on/off = WiFi+MQTT)
//   0 = disabled (no LED task, GPIO 2 left untouched, zero overhead)
#define STATUS_LED_ENABLED 1
