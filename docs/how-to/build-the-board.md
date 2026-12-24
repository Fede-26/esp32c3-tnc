# Build the board

This guide connects the ESP32-C3 to a handheld radio. The [list of what you need](../../README.md#what-you-need) is in the README, and the circuit in the
[hardware reference](../reference/hardware.md).

Build the circuit on a breadboard first and try it with your radio. The levels differ between radios, and a resistor is easier to change there.

## Solder

The layout is for a perfboard with separate pads, 14 by 9 holes, about 36 by 23 mm. The ESP32-C3 sits on two female rows of 8 contacts. Under it there are only resistors and
diodes that lie flat. The higher parts are next to it. One board with this layout was built, and it receives and transmits.

1. Solder the resistors and the diodes flat on the board, with their holes 10.16 mm apart, then the capacitors and the transistor, as in the picture. Watch the band of the diodes and the flat side of the
   transistor.

   ![Top side](../images/board-top.svg)

2. Turn the board and make the tracks. This picture is already mirrored. The dashed wire needs insulation.

   ![Bottom side](../images/board-bottom.svg)

3. Solder the two female rows and the four wires to the radio.

## Check before the first start

Leave the ESP32-C3 out and use a multimeter:

| Between                  | Expect                                 |
| ------------------------ | -------------------------------------- |
| 3V3 and GND              | About 20 kΩ, never a short circuit     |
| GPIO 3 and GND           | About 10 kΩ                            |
| GPIO 10 and the base     | 1 kΩ                                   |
| PTT and GND, radio apart | No connection                          |

## First start

1. Insert the ESP32-C3, with its USB connector towards row 1. **Do not connect the radio yet.**
2. Connect USB and run `tools/tnc.py PORT status`. `middle` must be near 1650 mV. If it is not, disconnect everything else from the 3V3 pin, such as a second
   board on the same breadboard, then check R2, R3, D1 and D2.
3. [Connect the radio](connect-a-radio.md). It must not transmit. If it does, unplug it and check Q1, R8 and R9.
4. [Set the volume and the transmit level](set-the-levels.md).
