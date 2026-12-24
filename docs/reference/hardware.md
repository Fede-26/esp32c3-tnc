# Hardware

## Board

ESP32-C3 with 4 MB of flash and a 0.42 inch OLED of 72 by 40 points, controller SSD1306, at I2C address 0x3C. Several makers sell it, often in purple or black, about 25 by 20 mm,
with two rows of 8 pins that are 17.78 mm apart. This project uses a purple one. Zephyr describes a board with the same display and pins as
[ESP32C3 0.42 OLED](https://docs.zephyrproject.org/latest/boards/01space/esp32c3_042_oled/doc/index.html).

Before you buy one, check that the display is on GPIO 5 and 6. For another wiring, change the pins in [`main/board.h`](../how-to/change-the-firmware.md#use-another-board).

The firmware also works without a display, for example on an ESP32-C3 Super Mini.

## Pins

| GPIO | Use                                             |
| ---- | ----------------------------------------------- |
| 3    | Sound from the radio, to the converter          |
| 7    | Sound to the radio, as pulses (PDM)             |
| 10   | PTT, high to transmit                           |
| 5    | Display, SDA                                    |
| 6    | Display, SCL                                    |
| 9    | **BOOT** button                                 |

Free: 0, 1, 4, 20 and 21. The chip reads 2, 8 and 9 when it starts, so the circuit leaves them alone.

## Circuit

![Circuit](../images/schematic.svg)

| Part       | Value                 | Purpose                                                               |
| ---------- | --------------------- | --------------------------------------------------------------------- |
| R1         | 1 kΩ                  | Limits the current into the diodes                                    |
| C1         | 100 nF (104)          | Keeps the direct voltage of the radio out                             |
| R2, R3     | 10 kΩ                 | Put the silent input in the middle, at 1.65 V                         |
| D1, D2     | 1N4007                | Keep the input between ground and 3.3 V if the volume is too high     |
| R4, C2     | 220 Ω, 100 nF (104)   | Turn the pulses into sound: they cut above 7 kHz                      |
| R5, R6, R7 | 10 kΩ, 10 kΩ, 220 Ω   | Divide the level by about 24 for the microphone input                 |
| C3         | 100 nF (104)          | Keeps the microphone supply of the radio out                          |
| R8         | 1 kΩ                  | Limits the current into the base                                      |
| R9         | 10 kΩ                 | Keeps the PTT off while the chip starts                               |
| Q1         | PN2222                | Connects PTT to ground. Its pins are emitter, base, collector, seen from the flat side |

All of these are parts of a classic Arduino starter kit. The [README](../../README.md#what-you-need) has the shopping list.

## Cables

| Signal | Baofeng, Kenwood plugs | Yaesu FT-70D, 3.5 mm with 4 contacts |
| ------ | ---------------------- | ------------------------------------ |
| SPK    | 2.5 mm plug, tip       | Tip                                  |
| GND    | 2.5 mm plug, sleeve    | Sleeve                               |
| MIC    | 3.5 mm plug, ring      | Contact 3 from the tip, second ring  |
| PTT    | 3.5 mm plug, sleeve    | Contact 3 too, through 2 kΩ          |

The Baofeng cable was tried in both directions. The FT-70D cable follows published circuits and was not tried yet. The [guide](../how-to/connect-a-radio.md) has the sources and the settings of the radios.

## Measured

| What                                     | Value                                      |
| ---------------------------------------- | ------------------------------------------ |
| Processor load of the modem              | 42 to 44 %, in all modes                   |
| Free memory                              | 35 kB with Bluetooth or its own network, 48 kB on another network, 101 kB with USB only |
| Swing of the audio pin                   | About 3.3 V at level 100, 3 V at 90        |
