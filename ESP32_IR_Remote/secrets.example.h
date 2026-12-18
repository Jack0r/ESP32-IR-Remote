// Copy this file to "secrets.h" (same folder) and fill in your own values.
// secrets.h is listed in .gitignore and will never be committed.
#pragma once

// WiFi
#define WIFI_SSID      "YOUR_WIFI_SSID"
#define WIFI_PASSWORD  "YOUR_WIFI_PASSWORD"

// MQTT broker (e.g. the Mosquitto add-on of Home Assistant)
#define MQTT_HOST      "192.168.0.10"
#define MQTT_PORT      1883
#define MQTT_USER      "YOUR_MQTT_USER"
#define MQTT_PASSWORD  "YOUR_MQTT_PASSWORD"

// Password for over-the-air updates from the Arduino IDE (Tools > Port > network port)
#define OTA_PASSWORD   "CHOOSE_AN_OTA_PASSWORD"
