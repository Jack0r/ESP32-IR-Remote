# ESP32-IR-Remote

An ESP32 that controls Logitech speakers with infrared,
triggered via MQTT. Works with Home Assistant, a Stream Deck or anything else
that can publish MQTT messages. Firmware updates over WiFi (OTA) are built in.

## Hardware

- ESP32 DevKit (board "ESP32 Dev Module" in the Arduino IDE)
- IR LED on **GPIO 4** (pin "D4"), ideally driven through an NPN transistor
  (e.g. BC547/2N2222) with a resistor for more range. Change `IR_SEND_PIN` in
  `config.h` for another pin.

## Build and flash

1. Install the [Arduino IDE](https://www.arduino.cc/en/software) and the
   **esp32** board package (Boards Manager, by Espressif).
2. Install the libraries via the Library Manager:
   - **IRremote** by Armin Joachimsmeyer
   - **PubSubClient** by Nick O'Leary
3. In the folder `ESP32_IR_Remote/`, copy `secrets.example.h` to `secrets.h`
   and fill in your WiFi, MQTT and OTA credentials. `secrets.h` is ignored by
   git and never ends up in the repository.
4. Optional: adjust pin, device name and topics in `config.h`.
5. Open `ESP32_IR_Remote/ESP32_IR_Remote.ino`, select **ESP32 Dev Module**
   and flash via USB once. Keep the default partition scheme (it has room for OTA).

### Updates over WiFi (OTA)

After the first USB flash, the device appears in the Arduino IDE under
**Tools > Port** as network port `logi-ir-remote`. Select it and upload as
usual; the IDE asks for the `OTA_PASSWORD` from `secrets.h`.
Your computer must be in the same network. If the port does not show up,
mDNS is probably blocked by the router.

## MQTT interface

| Topic               | Direction | Content |
|---------------------|-----------|---------|
| `logi/actions`      | to device | Command: number or name, optionally with repeat count |
| `logi/status`       | from device | `ok: vol_up x5`, `error: unknown command xyz`, `ota: update started` |
| `logi/availability` | from device | `online` / `offline` (retained, `offline` via Last Will) |

Commands can be sent as number or name (case-insensitive). Append `:<n>` to
send a command several times, e.g. `vol_up:5` (1 to 20).

| No. | Name        | Button          |
|----:|-------------|-----------------|
| 1   | `power`     | On / Off        |
| 2   | `mute`      | Mute            |
| 3   | `surround`  | 2.1 / 5.1       |
| 4   | `vol_down`  | Volume down     |
| 5   | `vol_up`    | Volume up       |
| 6   | `level`     | Channel level   |
| 7   | `aux`       | Input AUX       |
| 8   | `rca`       | Input RCA       |
| 9   | `fm`        | Radio           |
| 10  | `bt`        | Bluetooth       |
| 11  | `usb`       | USB             |
| 12  | `tune_down` | Tuning down     |
| 13  | `tune_up`   | Tuning up       |
| 14  | `scan`      | Scan            |

New buttons are added with one line in `commands.h`.

**Do not publish commands as retained messages.** The broker would resend
them every time the ESP reconnects, e.g. toggling the power after a restart.

### Home Assistant example

```yaml
mqtt:
  button:
    - name: "Speakers power"
      command_topic: "logi/actions"
      payload_press: "power"
      availability_topic: "logi/availability"
    - name: "Speakers volume up"
      command_topic: "logi/actions"
      payload_press: "vol_up:3"
      availability_topic: "logi/availability"
```

### Quick test from a shell

```sh
mosquitto_pub -h <broker> -u <user> -P <password> -t logi/actions -m vol_up:3
mosquitto_sub -h <broker> -u <user> -P <password> -t 'logi/#' -v
```

## Files

| File | Purpose |
|------|---------|
| `ESP32_IR_Remote.ino` | WiFi, MQTT, OTA and command handling |
| `commands.h`          | IR code table |
| `config.h`            | Pin, device name, topics, timings |
| `secrets.example.h`   | Template for your `secrets.h` |
