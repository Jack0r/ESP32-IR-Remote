// ESP32 IR remote controlled via MQTT. IR codes are in commands.h (default: Logitech speakers).
// Board: ESP32 Dev Module. Libraries: IRremote (Armin Joachimsmeyer), PubSubClient (Nick O'Leary).

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoOTA.h>

#include "config.h"
#include "secrets.h" // Credentials, see secrets.example.h

#ifndef OTA_PASSWORD
#error "OTA_PASSWORD missing in secrets.h - see secrets.example.h"
#endif

// IRremote settings, must be defined before including the library
#define DISABLE_CODE_FOR_RECEIVER // We only send, this saves flash and RAM
#define NO_LED_FEEDBACK_CODE      // No blinking of the onboard LED while sending
#include <IRremote.hpp>

#include "commands.h" // IR code table, needs the protocol names from IRremote.hpp

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

unsigned long lastMqttAttempt = 0;
unsigned long offlineSince    = 0; // 0 = currently online
bool otaStarted               = false;

// ---------------------------------------------------------------------------
// Commands
// ---------------------------------------------------------------------------

void publishStatus(const char *fmt, const char *arg) {
  char msg[64];
  snprintf(msg, sizeof(msg), fmt, arg);
  Serial.printf("[STATUS] %s\n", msg);
  mqtt.publish(TOPIC_STATUS, msg);
}

// Finds a command by number ("5") or by name ("vol_up"), case-insensitive.
const IrCommand *findCommand(const char *key) {
  char *end;
  long id = strtol(key, &end, 10);
  bool isNumber = (end != key && *end == '\0');

  for (size_t i = 0; i < IR_COMMAND_COUNT; i++) {
    if (isNumber ? (IR_COMMANDS[i].id == id) : (strcasecmp(IR_COMMANDS[i].name, key) == 0)) {
      return &IR_COMMANDS[i];
    }
  }
  return nullptr;
}

// Sends one button press
void sendIr(const IrCommand &cmd) {
  // Sony devices only react if the frame arrives at least three times
  int frameRepeats = (cmd.protocol == SONY) ? 2 : 0;
  IrSender.write(cmd.protocol, cmd.address, cmd.command, frameRepeats);
}

// Accepts "<number|name>" or "<number|name>:<repeat>", e.g. "5", "vol_up", "vol_up:5"
void handleCommand(char *text) {
  int repeat = 1;
  char *colon = strchr(text, ':');
  if (colon) {
    *colon = '\0';
    char *end;
    long r = strtol(colon + 1, &end, 10);
    if (end == colon + 1 || *end != '\0' || r < 1 || r > MAX_REPEAT) {
      publishStatus("error: invalid repeat count for %s", text);
      return;
    }
    repeat = (int)r;
  }

  const IrCommand *cmd = findCommand(text);
  if (!cmd) {
    publishStatus("error: unknown command %s", text);
    return;
  }

  for (int i = 0; i < repeat; i++) {
    if (i > 0) delay(REPEAT_GAP_MS);
    sendIr(*cmd);
  }

  char msg[48];
  snprintf(msg, sizeof(msg), "ok: %s x%d", cmd->name, repeat);
  publishStatus("%s", msg);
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

  // Trim surrounding whitespace (e.g. a trailing newline from a shell)
  char *text = buf;
  while (isspace((unsigned char)*text)) text++;
  char *last = text + strlen(text);
  while (last > text && isspace((unsigned char)last[-1])) *--last = '\0';

  Serial.printf("[MQTT] %s: %s\n", receivedTopic, text);
  handleCommand(text);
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
  WiFi.setHostname(DEVICE_NAME); // must be set before WiFi.mode() on older ESP32 cores
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true); // The ESP32 WiFi stack reconnects on its own, no blocking loop needed
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.printf("[WiFi] Connecting to %s\n", WIFI_SSID);
}

// ---------------------------------------------------------------------------
// OTA updates (Arduino IDE: Tools > Port > network port "logi-ir-remote")
// ---------------------------------------------------------------------------

void startOta() {
  ArduinoOTA.setHostname(DEVICE_NAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA
    .onStart([]() {
      Serial.println("[OTA] Update started");
      mqtt.publish(TOPIC_STATUS, "ota: update started");
      mqtt.publish(TOPIC_AVAILABILITY, "offline", true);
      mqtt.disconnect();
    })
    .onEnd([]() { Serial.println("[OTA] Done, restarting"); })
    .onProgress([](unsigned int done, unsigned int total) {
      static unsigned int lastPercent = 101;
      unsigned int percent = total ? (unsigned int)((uint64_t)done * 100 / total) : 0;
      if (percent != lastPercent && percent % 10 == 0) Serial.printf("[OTA] %u%%\n", percent);
      lastPercent = percent;
    })
    .onError([](ota_error_t error) { Serial.printf("[OTA] Error %u\n", error); });
  ArduinoOTA.begin();
  otaStarted = true;
  Serial.printf("[OTA] Ready as %s (%s)\n", DEVICE_NAME, WiFi.localIP().toString().c_str());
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

  // OTA needs WiFi only, so updates also work while the MQTT broker is down
  if (WiFi.status() == WL_CONNECTED) {
    if (!otaStarted) startOta();
    ArduinoOTA.handle();
  }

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
