# Solve a problem

Start with `tools/tnc.py PORT status`. The [reference](../reference/settings.md#status) explains each line.

## It receives nothing

- `volume` stays near 0: open the squelch, check the cable, and check that the plug sits deep enough.
- `middle` is far from 1650 mV: the receive circuit has a fault. Near 3000 mV, C1 is missing. About 100 mV too high, something else may
  load the 3V3 pin: a second board on the same breadboard did.
- The volume is good and `plain` does not grow: listen for packets. APRS uses 144.800 MHz in Europe and 144.390 MHz in North America.
- `lost` grows: the chip is too slow for something. Please open an issue.

## It decodes only strong stations

- [Set the volume](set-the-levels.md) again, with the squelch open.
- Move the board and the cable away from the antenna.
- Compare the modes. In a Wi-Fi mode the transmitter of the chip can disturb the audio. Bluetooth disturbs less, `mode=usb` not at all.

## The radio transmits all the time

Unplug it. Without a program in the chip R9 keeps the transistor off, so look for a short circuit around Q1. A packet can never keep the radio on for more than
about 6 seconds.

## Nobody decodes my packets

- Too loud is more common than too quiet: try `level=50`.
- Raise the delay: `delay=60`.
- If you use FX.25, turn it off to compare: `fx25=0`.

## The phone does not find the TNC

- The first line of the display must say `BLE`, and `visible` must be 1. It is 0 while another phone is connected.
- Before Android 12, apps need the location permission and location turned on to search for Bluetooth devices.
- Delete the TNC in the Bluetooth settings of the phone and connect again.

## The port does not answer

- Another program may use it: `lsof PORT`.
- Hold **BOOT**, press **RST**, release both, and write the firmware again.

## The display stays dark

`display=no` means that it does not answer at address 0x3C. Everything else works without it. The TNC looks for it again
every second. Version 0.1.0 looked only once at the start: press **RST**, or install a newer one.

## The pages or the menu move by themselves

Something pulls GPIO 9, the **BOOT** button, to ground. It can also change and save settings, so check them afterwards with `tools/tnc.py PORT settings`.

1. Turn the radio off and unplug it.
2. Look at the solder side around GPIO 9, in H2. Its pad connects to nothing. Search for a bridge or flux towards GPIO 10 in H1, GPIO 8 in H3 and R4 in I2.
3. Clean the pads with isopropyl alcohol, let them dry and try again.
