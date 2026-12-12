/*
 * Template for secrets.h - COMMITTED to git, contains placeholders only.
 *
 * Setup: copy this file to "secrets.h" in the same directory and replace
 * the placeholders with your real credentials. "secrets.h" is gitignored
 * and must never be committed.
 */
#pragma once

// ---- WiFi (station mode) ----
#define WIFI_SSID          "your_wifi_ssid"
#define WIFI_PASSWORD      "your_wifi_password"

// ---- MQTT broker ----
// Plain TCP, no TLS ("mqtts://" would enable TLS).
#define MQTT_BROKER_URI    "mqtt://your.broker.ip:1883"
#define MQTT_USERNAME      "your_mqtt_username"
#define MQTT_PASSWORD      "your_mqtt_password"
