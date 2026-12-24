# Connect a computer or a phone over USB

USB always works, in every mode. The TNC is a serial port that speaks KISS, and any speed is fine: this port has no real baud rate.

## Computer

- **Direwolf** and other programs that can open a serial KISS TNC: give them the port, such as `/dev/ttyACM0`.
- **Linux AX.25**: `kissattach /dev/ttyACM0 PORTNAME`.

## Phone

You need an Android phone with USB host (OTG). It also powers the TNC, so leave the power bank out. The mode of the TNC can stay on `BLE`.

- [Callstone](https://github.com/Fede-26/callstone): **Connections**, **Radio connection**, **USB**, then turn on **Receive**.
- [APRSdroid](https://github.com/ge0rg/aprsdroid): protocol **KISS**, link **USB**.

Allow the app to use the device when Android asks. Nobody has tried a phone on the USB port of this board yet. The same connection works between Callstone and the Pico version.

## One program at a time

Only one program at a time can open the port. To save power, turn the radio part of the chip off:

```sh
tools/tnc.py PORT mode=usb restart
```
