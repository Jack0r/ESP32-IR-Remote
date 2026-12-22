// IR codes of the remote. The table below is for Logitech speakers: to control another
// device, replace its lines with your own. The sketch IR_Code_Finder prints them for you.
//
// id        Number accepted via MQTT (1-255), must be unique
// name      Text command accepted via MQTT, must be unique. Max. 24 characters, no ':', not only digits
// protocol  Protocol constant of the IRremote library, e.g. NEC, SAMSUNG, SONY, RC5
// address, command  The code itself
#pragma once
#include <stdint.h>
// Needs decode_type_t from IRremote.hpp, which ESP32_IR_Remote.ino includes before this file

struct IrCommand {
  uint8_t       id;
  const char   *name;
  decode_type_t protocol;
  uint16_t      address;
  uint16_t      command;
};

const IrCommand IR_COMMANDS[] = {
  //  id  name         protocol  address  command
  {   1, "power",      NEC,      0x7484,  0xFF },
  {   2, "mute",       NEC,      0x7080,  0xB9 },
  {   3, "surround",   NEC,      0x7080,  0xEC }, // 2.1 / 5.1
  {   4, "vol_down",   NEC,      0x7484,  0xC8 },
  {   5, "vol_up",     NEC,      0x7080,  0xC7 },
  {   6, "level",      NEC,      0x7080,  0xC1 }, // channel level
  {   7, "aux",        NEC,      0x7080,  0xB4 },
  {   8, "rca",        NEC,      0x7080,  0xF9 },
  {   9, "fm",         NEC,      0x7080,  0xED },
  {  10, "bt",         NEC,      0x7080,  0xBA },
  {  11, "usb",        NEC,      0x7080,  0xEA },
  {  12, "tune_down",  NEC,      0x7080,  0xAE },
  {  13, "tune_up",    NEC,      0x7080,  0xAF },
  {  14, "scan",       NEC,      0x7282,  0xA8 },
};

const size_t IR_COMMAND_COUNT = sizeof(IR_COMMANDS) / sizeof(IR_COMMANDS[0]);
