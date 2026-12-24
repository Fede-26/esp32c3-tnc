# Display and button

![The pages](../images/display.png)

A short press on **BOOT** shows the next page. A press of a second opens the [menu](#menu).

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

## Menu

In the menu a short press goes to the next line. A long press changes the value, and goes on while you hold the button. Language and rotation show at once, the rest
takes effect after **Save**. After 30 seconds without a
press the menu closes and forgets the changes.

| Line           | Values                                                      | [Setting](settings.md) |
| -------------- | ----------------------------------------------------------- | ---------------------- |
| `Connection`   | `USB`, `BLE`, `HOTSPOT`, `WI-FI`. `WI-FI` only if your network has a name | `mode`   |
| `TX level`     | 10 to 100 %                                                 | `level`                |
| `TX delay`     | 100 to 1000 ms                                              | `delay`                |
| `TX FX.25`     | `OFF`, 16, 32, 64 bytes                                     | `fx25`                 |
| `Repair`       | `ON`, `OFF`                                                 | `repair`               |
| `Pairing code` | `ON`, `OFF`. Read [who can use your radio](../explanation/security.md) before you turn it off | `pairing` |
| `Language`     | `English`, `Italiano`                                       | `italian`              |
| `Rotate 180`   | `ON`, `OFF`. Turns the display upside down                  | `rotated`              |
| `Save`         | Keeps the changes, and restarts if one of them needs it     |                        |
| `Cancel`       | Forgets the changes                                         |                        |

Without a display there is no menu: a press of a second goes to the next mode and restarts.
