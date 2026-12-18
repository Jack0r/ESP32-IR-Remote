#include <WiFi.h>
#include <PubSubClient.h>
#include <Arduino.h>
#if !defined(ARDUINO_ESP32C3_DEV) // This is due to a bug in RISC-V compiler, which requires unused function sections :-(.
#define DISABLE_CODE_FOR_RECEIVER // Disables static receiver code like receive timer ISR handler and static IRReceiver and irparams data.
#endif
#include "PinDefinitionsAndMore.h"
#include <IRremote.hpp> // include the library

#include "secrets.h" // Credentials live here, see secrets.example.h

// WiFi
const char *ssid        = WIFI_SSID;
const char *password    = WIFI_PASSWORD;
// MQTT Broker
const char *mqtt_broker = MQTT_HOST;
const char *topic       = "logi/actions";
const char *user        = MQTT_USER;
const char *mqttpassword    = MQTT_PASSWORD;
const int  mqtt_port    = MQTT_PORT;

long lastReconnectAttempt = 0;

WiFiClient espClient;
PubSubClient mqtt_client(espClient);

boolean connect_mqtt() {
  mqtt_client.setServer(mqtt_broker, mqtt_port);
  mqtt_client.setCallback(mqtt_callback);
  while (!mqtt_client.connected()) {
    if (WiFi.status() != WL_CONNECTED) {
      connect_wifi();
    }
    String client_id = "esp32-";
    client_id += String(WiFi.macAddress());
    Serial.printf("[MQTT] The client %s connects to MQTT broker..", client_id.c_str());
    lastReconnectAttempt++;
    Serial.println(lastReconnectAttempt);
    if (mqtt_client.connect(client_id.c_str(),user,mqttpassword)) {
      Serial.println("[MQTT] MQTT broker connected");
      mqtt_client.publish(topic, "Lautsprecherfernbedienung Online");
      mqtt_client.subscribe(topic);
      lastReconnectAttempt = 0;
    } else {
      Serial.print("[MQTT] MQTT broker connection failed with state: ");
      Serial.println(mqtt_client.state());
      delay(2000);
      if(lastReconnectAttempt > 20){
        esp_restart();
      }
    }
    delay(1000);
  }
  return mqtt_client.connected();
}

void connect_wifi() {
  Serial.println();
  Serial.print("[WiFi] Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print("[WiFi] Connecting to WiFi..");
    lastReconnectAttempt++;
    Serial.println(lastReconnectAttempt);
    delay(1000);
    if(lastReconnectAttempt > 20){
      esp_restart();
    }
  }
  Serial.println("[WiFi] IP: " + WiFi.localIP().toString());
  Serial.printf("[WiFi] SSID: %s\n", WiFi.SSID().c_str());
  Serial.println((String)"[WiFi] RSSI: " + WiFi.RSSI() + " dB");
  lastReconnectAttempt = 0;
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  connect_wifi();
  connect_mqtt();
  Serial.print(F("[IR] Send IR signals at pin "));
  Serial.println(IR_SEND_PIN);
  IrSender.begin();
  disableLEDFeedback();
}

void mqtt_callback(char *topic, byte *payload, unsigned int length) {
    String messageTemp;
    Serial.print("[MQTT] Message arrived in topic: ");
    Serial.println(topic);
    Serial.print("[MQTT] Message: ");
    for (int i = 0; i < length; i++) {
        Serial.print((char)payload[i]);
        messageTemp += (char)payload[i];
    }
    int message = messageTemp.toInt();
    Serial.println();
    Serial.println("-----------------------");
    switch (message) {
      case 1: IrSender.sendNEC(0x7484, 0xFF, 0); Serial.println("-ON/OFF-"); break;
      case 2: IrSender.sendNEC(0x7080, 0xB9, 0); Serial.println("-MUTE-"); break;
      case 3: IrSender.sendNEC(0x7080, 0xEC, 0); Serial.println("-2.1/5.1-"); break;
      case 4: IrSender.sendNEC(0x7484, 0xC8, 0); Serial.println("-VolDN-"); break;
      case 5: IrSender.sendNEC(0x7080, 0xC7, 0); Serial.println("-VolUP-"); break;
      case 6: IrSender.sendNEC(0x7080, 0xC1, 0); Serial.println("-ChnLVL-"); break;
      case 7: IrSender.sendNEC(0x7080, 0xB4, 0); Serial.println("-AUX-"); break;
      case 8: IrSender.sendNEC(0x7080, 0xF9, 0); Serial.println("-RCA-"); break;
      case 9: IrSender.sendNEC(0x7080, 0xED, 0); Serial.println("-FM-"); break;
      case 10: IrSender.sendNEC(0x7080, 0xBA, 0); Serial.println("-BT-"); break;
      case 11: IrSender.sendNEC(0x7080, 0xEA, 0); Serial.println("-USB-"); break; 
      case 12: IrSender.sendNEC(0x7080, 0xAE, 0); Serial.println("-TunDN-"); break;
      case 13: IrSender.sendNEC(0x7080, 0xAF, 0); Serial.println("-TunUP-"); break;
      case 14: IrSender.sendNEC(0x7282, 0xA8, 0); Serial.println("-Scan-"); break;
    }
}

void loop() {
  if (WiFi.status() != WL_CONNECTED){
    connect_wifi();
  } else if (!mqtt_client.connected()) {
    connect_mqtt();
  } else {
    mqtt_client.loop();
  }
}