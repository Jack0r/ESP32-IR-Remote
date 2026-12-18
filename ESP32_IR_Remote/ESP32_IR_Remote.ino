// ESP32 IR remote for Logitech speakers, controlled via MQTT.
// Board: ESP32 Dev Module. Libraries: IRremote (Armin Joachimsmeyer), PubSubClient (Nick O'Leary).

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>

#include "config.h"
#include "secrets.h" // Credentials, see secrets.example.h

// IRremote settings, must be defined before including the library
#define DISABLE_CODE_FOR_RECEIVER // We only send, this saves flash and RAM
#define NO_LED_FEEDBACK_CODE      // No blinking of the onboard LED while sending
#include <IRremote.hpp>

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

unsigned long lastMqttAttempt = 0;
unsigned long offlineSince    = 0; // 0 = currently online

// ---------------------------------------------------------------------------
// IR
// ---------------------------------------------------------------------------

void handleCommand(int message) {
  switch (message) {
    case 1:  IrSender.sendNEC(0x7484, 0xFF, 0); Serial.println("-ON/OFF-"); break;
    case 2:  IrSender.sendNEC(0x7080, 0xB9, 0); Serial.println("-MUTE-"); break;
    case 3:  IrSender.sendNEC(0x7080, 0xEC, 0); Serial.println("-2.1/5.1-"); break;
    case 4:  IrSender.sendNEC(0x7484, 0xC8, 0); Serial.println("-VolDN-"); break;
    case 5:  IrSender.sendNEC(0x7080, 0xC7, 0); Serial.println("-VolUP-"); break;
    case 6:  IrSender.sendNEC(0x7080, 0xC1, 0); Serial.println("-ChnLVL-"); break;
    case 7:  IrSender.sendNEC(0x7080, 0xB4, 0); Serial.println("-AUX-"); break;
    case 8:  IrSender.sendNEC(0x7080, 0xF9, 0); Serial.println("-RCA-"); break;
    case 9:  IrSender.sendNEC(0x7080, 0xED, 0); Serial.println("-FM-"); break;
    case 10: IrSender.sendNEC(0x7080, 0xBA, 0); Serial.println("-BT-"); break;
    case 11: IrSender.sendNEC(0x7080, 0xEA, 0); Serial.println("-USB-"); break;
    case 12: IrSender.sendNEC(0x7080, 0xAE, 0); Serial.println("-TunDN-"); break;
    case 13: IrSender.sendNEC(0x7080, 0xAF, 0); Serial.println("-TunUP-"); break;
    case 14: IrSender.sendNEC(0x7282, 0xA8, 0); Serial.println("-Scan-"); break;
    default:
      Serial.printf("[IR] Unknown command: %d\n", message);
      mqtt.publish(TOPIC_STATUS, "error: unknown command");
      break;
  }
}

// ---------------------------------------------------------------------------
// MQTT
// ---------------------------------------------------------------------------

void onMqttMessage(char *receivedTopic, byte *payload, unsigned int length) {
  // Copy into a zero-terminated buffer, ignore anything too long to be a command
  char buf[32];
  if (length == 0 || length >= sizeof(buf)) {
    Serial.printf("[MQTT] Ignored message with length %u on %s\n", length, receivedTopic);
    return;
  }
  memcpy(buf, payload, length);
  buf[length] = '\0';
  Serial.printf("[MQTT] %s: %s\n", receivedTopic, buf);

  char *end;
  long value = strtol(buf, &end, 10);
  while (*end == ' ' || *end == '\r' || *end == '\n') end++;
  if (end == buf || *end != '\0') {
    Serial.println("[MQTT] Not a number, ignored");
    mqtt.publish(TOPIC_STATUS, "error: not a number");
    return;
  }
  handleCommand((int)value);
}

bool connectMqtt() {
  String clientId = String(DEVICE_NAME) + "-" + String((uint32_t)ESP.getEfuseMac(), HEX);
  Serial.printf("[MQTT] Connecting to %s:%d as %s ... ", MQTT_HOST, MQTT_PORT, clientId.c_str());

  // Last Will: the broker publishes "offline" if the device disappears without saying goodbye
  if (!mqtt.connect(clientId.c_str(), MQTT_USER, MQTT_PASSWORD,
                    TOPIC_AVAILABILITY, 1, true, "offline")) {
    Serial.printf("failed, state %d\n", mqtt.state());
    return false;
  }
  Serial.println("connected");
  mqtt.publish(TOPIC_AVAILABILITY, "online", true);
  mqtt.subscribe(TOPIC_COMMAND);
  return true;
}

// ---------------------------------------------------------------------------
// WiFi
// ---------------------------------------------------------------------------

void startWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(DEVICE_NAME);
  WiFi.setAutoReconnect(true); // The ESP32 WiFi stack reconnects on its own, no blocking loop needed
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.printf("[WiFi] Connecting to %s\n", WIFI_SSID);
}

// ---------------------------------------------------------------------------

void setup() {
  Serial.begin(115200);
  delay(500);

  // IR first, so that commands arriving right after the MQTT connect can be sent
  IrSender.begin(); // uses IR_SEND_PIN
  Serial.printf("[IR] Sending on GPIO %d\n", IR_SEND_PIN);

  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMqttMessage);

  startWifi();
}

void loop() {
  unsigned long now = millis();

  if (WiFi.status() == WL_CONNECTED && mqtt.connected()) {
    offlineSince = 0;
    mqtt.loop();
    return;
  }

  // Offline: remember since when, and restart as a last resort
  if (offlineSince == 0) offlineSince = now;
  if (now - offlineSince > OFFLINE_RESTART_MS) {
    Serial.println("[SYS] Offline for too long, restarting");
    ESP.restart();
  }

  // WiFi reconnects in the background. Once it is up, try MQTT every few seconds without blocking.
  if (WiFi.status() == WL_CONNECTED && now - lastMqttAttempt > RECONNECT_INTERVAL_MS) {
    lastMqttAttempt = now;
    connectMqtt();
  }
}
