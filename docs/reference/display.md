# Display and button

![The pages](../images/display.png)

A short press on **BOOT** shows the next page. A press of a second and a half goes to the next mode and restarts: Bluetooth, own network, your network, USB.

If you hold **BOOT** while the board gets power, it waits for a new firmware and the display stays dark. Disconnect it and connect it again.

## State

| Line | Shows                                                                                                                  |
| ---- | ---------------------------------------------------------------------------------------------------------------------- |
| 1    | Mode. On the right `TX` while it transmits, `RX` while it hears data, `ON` while a program is connected, or else `--`  |
| 2    | [Volume](../how-to/set-the-levels.md) of the radio. Inverted if it is wrong                                            |
| 3    | Received packets since the start                                                                                       |
| 4    | Packets from programs since the start                                                                                  |
| 5    | Last station heard, or the name of the TNC before the first one                                                        |

## Last packet

The sender and the start of the text. A message shows the addressee after `>`.

## Connection

The name of the TNC, and what a phone needs to connect: password, address, or whether it is connected.

While a phone pairs, the code covers every page.
