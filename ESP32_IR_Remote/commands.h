// IR codes of the Logitech speaker remote (NEC protocol, 16-bit address).
// To add a button: append a line. "id" is the number accepted via MQTT,
// "name" the text command. Both work on the command topic.
#pragma once
#include <stdint.h>

struct IrCommand {
  uint8_t     id;
  const char *name;
  uint16_t    address;
  uint8_t     command;
};

const IrCommand IR_COMMANDS[] = {
  //  id  name         address  command
  {   1, "power",      0x7484,  0xFF },
  {   2, "mute",       0x7080,  0xB9 },
  {   3, "surround",   0x7080,  0xEC }, // 2.1 / 5.1
  {   4, "vol_down",   0x7484,  0xC8 },
  {   5, "vol_up",     0x7080,  0xC7 },
  {   6, "level",      0x7080,  0xC1 }, // channel level
  {   7, "aux",        0x7080,  0xB4 },
  {   8, "rca",        0x7080,  0xF9 },
  {   9, "fm",         0x7080,  0xED },
  {  10, "bt",         0x7080,  0xBA },
  {  11, "usb",        0x7080,  0xEA },
  {  12, "tune_down",  0x7080,  0xAE },
  {  13, "tune_up",    0x7080,  0xAF },
  {  14, "scan",       0x7282,  0xA8 },
};

const size_t IR_COMMAND_COUNT = sizeof(IR_COMMANDS) / sizeof(IR_COMMANDS[0]);
