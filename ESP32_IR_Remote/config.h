// Non-secret settings. Adjust to your hardware and MQTT setup.
#pragma once

// Name of the device on the network (WiFi hostname, MQTT client id prefix, OTA name)
#define DEVICE_NAME          "logi-ir-remote"

// GPIO the IR LED (or its transistor) is connected to. GPIO 4 = pin "D4" on the ESP32 DevKit.
#define IR_SEND_PIN          4

// MQTT topics
#define TOPIC_COMMAND        "logi/actions"       // Commands to the device (e.g. "5" or "vol_up")
#define TOPIC_STATUS         "logi/status"        // Feedback from the device (last command, errors)
#define TOPIC_AVAILABILITY   "logi/availability"  // "online" / "offline" (retained, offline via Last Will)

// Reconnect behaviour
#define RECONNECT_INTERVAL_MS   5000UL            // Wait between MQTT connection attempts
#define OFFLINE_RESTART_MS      (5UL * 60UL * 1000UL) // Restart the ESP if offline this long

// Repeated commands, e.g. "vol_up:5"
#define MAX_REPEAT           20      // Upper limit for the repeat count
#define REPEAT_GAP_MS        150     // Pause between repeated IR frames
