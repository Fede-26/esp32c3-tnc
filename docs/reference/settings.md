# Settings and commands

Settings survive a restart. Change them with `tools/tnc.py PORT NAME=VALUE`, in the [menu](display.md#menu) of the display, or on the page
`http://192.168.4.1` while the TNC makes its own network.

## Settings

| Name          | Values                              | Standard | Meaning                                                             | Takes effect |
| ------------- | ----------------------------------- | -------- | ------------------------------------------------------------------- | ------------ |
| `mode`        | `ble`, `hotspot`, `network`, `usb`  | `ble`    | The connection next to USB                                          | Restart      |
| `delay`       | 0 to 255                            | 50       | Time between PTT and data, 10 ms each                               | Restart      |
| `persistence` | 0 to 255                            | 63       | Chance to transmit in a free slot, of 256                           | Restart      |
| `slot`        | 1 to 255                            | 10       | Wait before the next try, 10 ms each                                | Restart      |
| `level`       | 1 to 100                            | 90       | Transmitted sound, as a percentage                                  | Next packet  |
| `fx25`        | 0, 16, 32, 64                       | 0        | Check bytes in transmitted packets. 0 turns FX.25 off               | Next packet  |
| `repair`      | 0, 1                                | 1        | Repair of received packets with wrong bits                          | Restart      |
| `pairing`     | 0, 1                                | 1        | Bluetooth asks for a code                                           | Restart      |
| `italian`     | 0, 1                                | 0        | Language of the display                                             | At once      |
| `rotated`     | 0, 1                                | 0        | Turns the display by 180 degrees                                    | At once      |
| `ssid`        | up to 32 bytes                      | empty    | Name of your network                                                | Restart      |
| `password`    | 8 to 64 characters, or empty        | empty    | Its password. Empty for an open network. No command shows it        | Restart      |

A program can change `delay`, `persistence` and `slot` with KISS commands too. Those values last until the restart.

## Commands

| Command    | Effect                                                                          |
| ---------- | ------------------------------------------------------------------------------- |
| `status`   | Shows the numbers of the next table                                             |
| `settings` | Shows the settings, without passwords                                           |
| `test`     | Makes, disturbs and decodes 20 packets inside the chip. Transmits nothing. Reception stops for some seconds |
| `sample`   | Passes a made-up packet to the connected programs and to the display. Transmits nothing |
| `forget`   | Forgets the paired phones. Only in Bluetooth mode                               |
| `restart`  | Restarts the TNC                                                                |

## Status

| Line           | Meaning                                                                    |
| -------------- | -------------------------------------------------------------------------- |
| `name`         | Name on Bluetooth and Wi-Fi                                                |
| `display`      | Whether the display answers                                                |
| `visible`      | 1 while phones can find the TNC over Bluetooth                             |
| `connected`    | 1 while a program is connected. Always 1 with `mode=usb`                   |
| `volume`       | Effective value of the received sound. Good from 200 to 600 mV             |
| `middle`       | Average voltage of the input. Near 1650 mV with the circuit                |
| `load`         | Part of the processor that the modem uses                                  |
| `plain`        | Packets that arrived without errors                                        |
| `repaired`     | Packets where one or two tones were wrong                                  |
| `corrected`    | Packets that needed the check bytes of FX.25                               |
| `lost`         | Pieces of 10 ms that the modem had no time for. Should stay 0              |
| `samples`      | Samples that reached the modem, about 13 158 each second                   |
| `memory`       | Free bytes                                                                 |
| `least memory` | The lowest value since the start                                           |
| `uptime`       | Time since the start                                                       |
