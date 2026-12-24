# The modem

A packet of APRS has 1200 bits per second and no redundancy: one wrong bit, and the checksum rejects everything. This page tells how the TNC gets more of them right.

## From sound to tones

1. A high-pass filter removes hum and the direct voltage.
2. Two paths go on in parallel. One cuts clicks down to little more than the tones, because a single click makes the filters ring for several bits. The other leaves them. Cutting helps with
   ignition noise and hurts when a loud sound lies outside the tones, and each path finds packets that the other one loses.
3. A band filter keeps 800 to 2600 Hz, what the two tones and their changes need.
4. Each tone is multiplied with a sine and a cosine of its frequency and filtered. The two sizes that remain tell how much of each tone is there.

## From tones to bits

Radios change the balance of the two tones. Some make 2200 Hz three times weaker than 1200 Hz, others the opposite. So eight slicers in each path compare them with a different factor, from 0.4 to 4.
They all run at once, and the first one with a correct checksum wins.

Each slicer follows the clock of the sender. It ignores zero crossings with almost no sound around them: they come from noise, and would move the clock during a short gap.

## Repair

For each bit the slicer also keeps how sure it was. If the checksum is wrong, it turns the least sure tones around, one and then two at a time among the eight worst, and tries again. A wrong frame could
pass the 16 bits of the checksum by chance. So a repaired frame also has to look like APRS, with valid callsigns and the usual control bytes, and a frame with many doubtful tones is not tried at all.

## FX.25

[FX.25](https://en.wikipedia.org/wiki/FX.25_Forward_Error_Correction) puts a Reed-Solomon code after the frame: with 16 check bytes a receiver corrects 8 wrong bytes, wherever they are. The frame inside stays ordinary AX.25,
so receivers without FX.25 decode it as before.

The price is time on the air. A packet of 80 bytes takes 0.55 seconds, and 1 second with 16 check bytes, because only a few block sizes exist. So reception is always on, and transmission is off until
you turn it on.

It helps against short gaps and clicks. Against even noise it helps less: the tag at the start must arrive too.

## Measurements

Packets decoded, more is better. The recordings were made for these tests, with 200 packets each and more and more noise. The filters were tuned on others. Direwolf is
version 1.7.

| 200 packets with                       | esp32c3-tnc | Direwolf | Direwolf `-P A+ -F 1` |
| -------------------------------------- | ----------- | -------- | --------------------- |
| All eight kinds of noise, 1600 packets | **1002**    | 658      | 879                   |

| 100 packets of Direwolf's `gen_packets` | esp32c3-tnc | Direwolf | Direwolf `-P A+ -F 1` |
| --------------------------------------- | ----------- | -------- | --------------------- |
| AX.25                                   | **44**      | 35       | 40                    |
| FX.25, 16 check bytes                   | **50**      | 43       | 47                    |
| FX.25, 32 check bytes                   | 50          | 47       | **51**                |

| Packets from a real radio, recorded with a microphone | esp32c3-tnc | Direwolf | Direwolf `-P A+ -F 1` |
| ----------------------------------------------------- | ----------- | -------- | --------------------- |
| First recording, with loud noise in the room          | 10          | 9        | 10                    |
| Second recording, 12 packets                          | 12          | 12       | not measured          |

On the first table the modem of our [pico_tnc](https://github.com/Fede-26/pico_tnc) decodes 741 packets. It has one path, four fixed slicers next to the original one, and no repair. The second path of this modem alone, with the repair, decodes 982, and the
first one alone 816. Both together are only a little better than the second one.

Without the repair, 795 instead of 1002 packets of the first table arrive. In 6400 noisy packets no wrong one was accepted, and none in five minutes of pure noise.

These numbers have limits. Most of the noise is computed, by the same people who wrote the modem. They come from a computer, where the sound did not pass through the converter of the chip. No comparison on the air exists yet.
