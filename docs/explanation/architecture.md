# How the firmware works

```text
radio ─ converter ─ receiver.c ─ modem ─ links.c ┬ usb.c
                                                 ├ ble.c
                                                 └ tcp.c, wifi.c
radio ─ PTT, sound ─ transmitter.c ─ modem ──────┘
```

`components/modem` knows nothing about the chip: no memory allocation, no hardware, integers in everything that runs for each sample, because the ESP32-C3 has no
floating point unit. The same files run on a computer, where the tests are.

## Receiving

The converter of the chip runs at 52.6 kHz. The noise of its single samples would hide weak packets, so `receiver.c` filters them and keeps one in four. 5 MHz divided by 95 comes closest to
four times 13 200 Hz, the rate of the modem, and the difference of 0.3 % does not matter to it.

A task with high priority only empties the converter. The modem works in another one, with 0.6 seconds of sound between them, because the repair of a long packet takes longer than the
10 ms of a block.

## Transmitting

The chip has no analogue output. Its I2S unit makes a fast row of pulses whose density follows the sound, and a resistor with a capacitor smooths it. This needs no work from the
processor, so Bluetooth and Wi-Fi cannot disturb the tones.

Before it transmits, `transmitter.c` waits for a free channel and then rolls dice for each slot, as KISS describes, so that two stations do not start together. "Free" means that no slicer
follows data: noise from an open squelch does not block the channel, but voice does not either.

The PTT must never stay on:

- `main.c` turns it off before anything else, and R9 holds it off while the chip starts.
- The whole packet is ready in memory before the PTT goes on, and its size has a limit.
- Each wait during the transmission has a time limit, and after an error the PTT goes off.
- If the program hangs, the watchdog restarts the chip.

## Connections

One packet from the radio goes to all connected programs. Any of them can transmit.

Only one of Bluetooth and Wi-Fi runs at a time. Both together would not leave enough memory next to the 65 kB of the modem, and they would share one antenna. A change of mode restarts the
chip, which is simpler than stopping either of them, and takes a second.

Nobody waits for a slow program: a frame that does not fit is dropped whole, or the TCP connection ends. Half a frame would damage the next one.

## Display

`screen.c` draws into memory and knows nothing about the display, so a computer can draw the same pictures. `display.c` sends them only when something changed.
