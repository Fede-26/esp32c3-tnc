# esp32c3-tnc

A packet radio TNC on an ESP32-C3 board that costs a few euros, with a small display. It connects a handheld radio to an APRS app over Bluetooth, Wi-Fi or
USB. The other parts are those of a classic Arduino starter kit.

The Bluetooth connection was developed for [Callstone](https://github.com/Fede-26/callstone), my APRS app for Android.

![The TNC soldered on a perfboard, with the display on](docs/images/soldered-board.jpg)

![The pages of the display](docs/images/display.png)

- **1200 baud AFSK**, the packet radio of VHF, in both directions.
- **KISS** over USB, over Bluetooth Low Energy, and over TCP on its own Wi-Fi network or on yours.
- **Decodes weak and distorted packets**: 16 slicers, filters against hum and clicks, and repair of wrong bits. In our [measurements](docs/explanation/modem.md#measurements)
  it decodes more packets than Direwolf 1.7 with its standard options.
- **FX.25** forward error correction. Older receivers still decode the packets.
- **Menu on the display**, with one button, that saves the settings.
- **Shows the volume** of the radio as low, good or high, the last station and its message.
- **Pairs with a code** on the display, so that nobody else transmits with your radio.

## What you need

**The board**: an ESP32-C3 with a 0.42 inch OLED on it, a **BOOT** button and USB-C. It has two rows of 8 pins and measures about 25 by 20 mm. Shops sell it
under several names: search for `ESP32-C3 0.42 OLED`. This project uses a purple one. The display must be on GPIO 5 (SDA) and 6 (SCL), as on the
[ESP32C3 0.42 OLED](https://docs.zephyrproject.org/latest/boards/01space/esp32c3_042_oled/doc/index.html) in the Zephyr documentation. The [hardware reference](docs/reference/hardware.md#board) has the details.

**From an Arduino starter kit**, or bought apart for little money:

| Quantity | Part                                                     |
| -------- | -------------------------------------------------------- |
| 5        | Resistor, 10 kΩ                                          |
| 2        | Resistor, 1 kΩ                                           |
| 2        | Resistor, 220 Ω                                          |
| 3        | Ceramic capacitor, 100 nF, marked 104                    |
| 2        | Diode, 1N4007                                            |
| 1        | NPN transistor, PN2222                                   |
| 1        | Breadboard, with jumper wires                            |

Kits differ, so check yours against the list.

**Not in the kit**:

- a handheld radio, and a [cable or plugs](docs/how-to/connect-a-radio.md) for its microphone and speaker sockets,
- a USB-C cable that carries data,
- a multimeter, to check the circuit before the first start,
- for the soldered version, a perfboard of at least 14 by 9 holes, two female rows of 8 contacts and a soldering iron.

To try the firmware alone, the board and the USB cable are enough: see the [tutorial](docs/tutorials/first-packets.md).

## Status

On a breadboard and soldered on the perfboard, with a Baofeng, it receives and transmits: packets went from a phone with [Callstone](https://github.com/Fede-26/callstone), over Bluetooth, to a second radio and back. The soldered board does the same with an FT-70D, tested from a computer over USB.
Transmission works with FX.25 too. The [measurements](docs/explanation/modem.md#with-radios) have the numbers. The Baofeng transmitted into a dummy load, so the range on the air is unknown.

Not tested yet: a connection from a phone over Wi-Fi.

## Apps for Android

The Bluetooth mode is made for [Callstone](https://github.com/Fede-26/callstone), and was tested only with it. It follows the open [BLE KISS API](https://github.com/hessu/aprs-specs/blob/master/BLE-KISS-API.md), so other apps
that know this profile can use it too.

|           | [Callstone](https://github.com/Fede-26/callstone) | [APRSdroid](https://github.com/ge0rg/aprsdroid) |
| --------- | ------------------------ | --------------------------------------- |
| Bluetooth | Yes, tested with a radio | No, it only knows classic Bluetooth     |
| USB       | Yes, not tested yet      | It has KISS over USB, not tested yet    |
| Wi-Fi     | Yes, not tested yet      | It has KISS over TCP, not tested yet    |

USB works in every mode, so it is there when Bluetooth is not. The guides: [Bluetooth](docs/how-to/connect-over-bluetooth.md), [USB](docs/how-to/connect-over-usb.md), [Wi-Fi](docs/how-to/connect-over-wifi.md).

## The version for the Raspberry Pi Pico

[pico_tnc](https://github.com/Fede-26/pico_tnc) uses the same radio circuit with a Raspberry Pi Pico or an RP2040-Zero.

|                                   | esp32c3-tnc              | pico_tnc                                       |
| --------------------------------- | ------------------------ | ---------------------------------------------- |
| Connection                        | Bluetooth, Wi-Fi, USB    | USB, serial wires                              |
| Display                           | Yes, with a menu         | No, an LED shows the volume                    |
| TNC with commands and a mailbox   | No, KISS only            | Yes, or KISS                                   |
| Transmit level                    | In the settings          | With resistors                                 |
| Packets decoded in the same test  | 1002 of 1600             | 741 of 1600                                    |
| Tried with a radio                | Yes, with a Baofeng      | Yes, with a Baofeng                            |

## Documentation

The pages in [`docs/`](docs/README.md) are organised with [Diátaxis](https://diataxis.fr/). Start with the tutorial: it needs no radio and no soldering.

### [Tutorial](docs/README.md#tutorial): learn by doing

- [Your first packets, without a radio](docs/tutorials/first-packets.md)

### [How-to guides](docs/README.md#how-to-guides): do one thing

- [Build the board](docs/how-to/build-the-board.md)
- [Connect a Baofeng or a Yaesu FT-70D](docs/how-to/connect-a-radio.md)
- [Set the volume and the transmit level](docs/how-to/set-the-levels.md)
- [Connect a phone over Bluetooth](docs/how-to/connect-over-bluetooth.md)
- [Connect over Wi-Fi](docs/how-to/connect-over-wifi.md)
- [Connect a computer or a phone over USB](docs/how-to/connect-over-usb.md)
- [Solve a problem](docs/how-to/solve-a-problem.md)
- [Change the firmware](docs/how-to/change-the-firmware.md)

### [Reference](docs/README.md#reference): look up a fact

- [Hardware](docs/reference/hardware.md): pins, parts, circuit, cables
- [Settings and commands](docs/reference/settings.md)
- [Protocols](docs/reference/protocols.md): KISS, Bluetooth, TCP, AX.25, FX.25
- [Display and button](docs/reference/display.md)

### [Explanation](docs/README.md#explanation): understand how and why

- [How the firmware works](docs/explanation/architecture.md)
- [The modem](docs/explanation/modem.md)
- [Who can use your radio](docs/explanation/security.md)

You need an amateur radio licence to transmit.

## Licence

[BSD 3-Clause](LICENSE). Parts by others are in [THIRD-PARTY.md](THIRD-PARTY.md).
