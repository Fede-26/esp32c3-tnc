# Set the volume and the transmit level

## Volume of the radio

1. Turn off the battery saving of the radio, which cuts the start of packets.
2. Open the squelch. You hear noise, and the display shows the volume.
3. Turn the volume knob of the radio until the display says `VOL GOOD`.

| Display    | Meaning                                         |
| ---------- | ----------------------------------------------- |
| `NO AUDIO` | Nothing arrives. The squelch may be closed      |
| `VOL LOW`  | Weak packets get lost                           |
| `VOL GOOD` | Right                                           |
| `VOL HIGH` | The converter of the chip cuts the sound        |

`tools/tnc.py PORT status` gives the exact number. Aim for 200 to 600 mV.

You can close the squelch again, but then the TNC loses the packets that are too weak to open it. The display keeps the last volume for some seconds after the
sound ends.

## Transmit level

You need a second radio, and a dummy load or a free channel. Most radios distort when the level is too high, and then nobody decodes you.
The default of 90 was right for a Baofeng.

1. Send a packet from your app and listen to it on the second radio.
2. Compare it with the packets of other stations. Yours should be a little quieter than the loudest ones.
3. To lower the level: `tools/tnc.py PORT level=50`. It takes effect with the next packet.
4. If 100 is too quiet, replace R7 with a larger resistor, up to 1 kΩ.

## Transmit delay

If other stations miss your packets although they sound clean, the radio may cut their start. Raise the delay, in steps of 10 ms:

```sh
tools/tnc.py PORT delay=60
```
