# Connect a Baofeng or a Yaesu FT-70D

The board has four wires for the radio: SPK, MIC, PTT and GND. Only the plug changes from one radio to the other.

[Build the board](build-the-board.md) and check it first. For the first test use a dummy load or the lowest power.

## Baofeng UV-5R and radios with the same two plugs

You need a 2.5 mm and a 3.5 mm stereo plug. The easy way is to cut the cable of a cheap speaker microphone. Its colours differ between makers, so find each wire with a multimeter.

| Wire of the board | Contact               |
| ----------------- | --------------------- |
| SPK               | 2.5 mm plug, tip      |
| GND               | 2.5 mm plug, sleeve   |
| MIC               | 3.5 mm plug, ring     |
| PTT               | 3.5 mm plug, sleeve   |

The two sleeves are different signals. If you join them, the radio transmits. The tip of the 3.5 mm plug and the ring of the 2.5 mm plug stay free.

Set the radio:

1. Battery saving off (`SAVE`), dual watch off (`TDR`), VOX off.
2. Squelch at 0 (`SQL`), at least for the first tests.
3. The APRS frequency of your region in the upper line, without tones and without a repeater shift.

## Yaesu FT-70DR and FT-70DE

You need one 3.5 mm plug with 4 contacts (TRRS). Microphone and PTT share a contact: the radio transmits when 2 kΩ connect it to ground. Two resistors of 1 kΩ in a row do the same.

| Wire of the board | Contact                        |
| ----------------- | ------------------------------ |
| SPK               | 1, tip                         |
| GND               | 4, sleeve                      |
| MIC               | 3, second ring, directly       |
| PTT               | 3, second ring, **through 2 kΩ** |

Count the contacts from the tip: 1 is the tip, 2 the first ring, 3 the second ring and 4 the sleeve, next to the handle. The [schematic](../images/schematic.svg) shows them.

Contact 2 carries the clone data of the radio. Leave it free. Put the 2 kΩ inside the plug or the cable, so that the same board also fits a Baofeng.

Set the radio:

1. Turn AMS off, with a long press of **AMS**, and choose FM. Otherwise the radio may change to digital.
2. Set mode `48 RX SAVE`: `OFF`.
3. Open the squelch, at least for the first tests.
4. The APRS frequency of your region, without tones and without a repeater shift.

The FT-70D has no control for the microphone level. Set it on the [TNC](set-the-levels.md#transmit-level).

This cable was tried with this board and a Baofeng as the second radio, close together: 5 of 5 packets in each direction, with `level=80`. The circuit with 2 kΩ and the advice about `RX SAVE` are in the
[Advance Manual](https://www.yaesu.com/Files/DFDF4D53-1B78-7375-E6C7A6E4B192BE13/FT-70DR_DE_AM_ENG_1907-F.pdf) of the radio, page 43. The contacts of the plug are in an
[interface by Masters Communications](https://www.masterscommunications.com/products/radio-adapter/dra/pdf/FT70D-Soundcard-TNC-Interface.pdf) that works with an FT-70D. The manual has a capacitor of 10 µF for
the microphone, and this board 100 nF, which makes the low tone a little weaker. If your packets sound clean but nobody decodes them, try 1 µF or more for C3, with its positive side towards the radio if it has one.

## Check

1. Turn the radio off, plug the cable in, and turn the radio on. It must stay in receive. If it transmits, unplug it: PTT touches GND, or the plug is not fully in.
2. With the squelch open, turn the volume up until the display says `VOL GOOD`.
3. Tune a second radio to the same frequency and send a packet from your app. Then [set the transmit level](set-the-levels.md#transmit-level).
