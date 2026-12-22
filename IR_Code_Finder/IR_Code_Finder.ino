// Reads the IR codes of your own remote and prints them as finished lines for commands.h.
// Flash this once, press the buttons, copy the lines, then flash ESP32_IR_Remote.
// Board: ESP32 Dev Module. Library: IRremote (Armin Joachimsmeyer).
// Needs a 38 kHz IR receiver module, e.g. VS1838B or TSOP38238, powered with 3.3 V.

#include <Arduino.h>
#include <IRremote.hpp>

#define IR_RECEIVE_PIN 14 // GPIO the OUT pin of the receiver module is connected to

int nextId = 1;

// Name of the protocol as written in commands.h, nullptr if ESP32_IR_Remote cannot send it.
const char *protocolConstant(decode_type_t protocol) {
  switch (protocol) {
    case NEC:                 return "NEC";
    case NEC2:                return "NEC2";
    case ONKYO:               return "ONKYO";
    case APPLE:               return "APPLE";
    case SAMSUNG:             return "SAMSUNG";
    case SAMSUNG48:           return "SAMSUNG48";
    case SAMSUNGLG:           return "SAMSUNGLG";
    case SONY:                return "SONY";
    case PANASONIC:           return "PANASONIC";
    case DENON:               return "DENON";
    case SHARP:               return "SHARP";
    case LG:                  return "LG";
    case JVC:                 return "JVC";
    case RC5:                 return "RC5";
    case RC6:                 return "RC6";
    case KASEIKYO_JVC:        return "KASEIKYO_JVC";
    case KASEIKYO_DENON:      return "KASEIKYO_DENON";
    case KASEIKYO_SHARP:      return "KASEIKYO_SHARP";
    case KASEIKYO_MITSUBISHI: return "KASEIKYO_MITSUBISHI";
    default:                  return nullptr;
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  IrReceiver.begin(IR_RECEIVE_PIN);
  Serial.printf("\nIR receiver ready on GPIO %d. Press a button on your remote.\n", IR_RECEIVE_PIN);
}

void loop() {
  if (!IrReceiver.decode()) return;

  const IRData &ir = IrReceiver.decodedIRData;
  const char *protocol = protocolConstant(ir.protocol);

  if (ir.flags & (IRDATA_FLAGS_IS_REPEAT | IRDATA_FLAGS_IS_AUTO_REPEAT)) {
    // Button is being held down, the code was already printed
  } else if (ir.flags & (IRDATA_FLAGS_WAS_OVERFLOW | IRDATA_FLAGS_PARITY_FAILED)) {
    Serial.println("// Received incorrectly, please press again");
  } else if (ir.protocol == UNKNOWN) {
    Serial.println("// Unknown signal or noise, please press again");
  } else if (!protocol) {
    Serial.printf("// Protocol %s is not supported by ESP32_IR_Remote\n", IrReceiver.getProtocolString());
  } else if (ir.protocol == SONY && ir.numberOfBits != 12) {
    Serial.printf("// Sony code with %u bits, only 12 bits are supported\n", (unsigned)ir.numberOfBits);
  } else {
    Serial.printf("  { %3d, \"button_%d\", %s, 0x%X, 0x%X },\n",
                  nextId, nextId, protocol, (unsigned)ir.address, (unsigned)ir.command);
    nextId++;
  }

  IrReceiver.resume();
}
