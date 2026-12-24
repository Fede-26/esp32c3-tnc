# Connect a computer over USB

USB always works, in every mode. The TNC is a serial port that speaks KISS, and any speed is fine: this port has no real baud rate.

- **Direwolf** and other programs that can open a serial KISS TNC: give them the port, such as `/dev/ttyACM0`.
- **Linux AX.25**: `kissattach /dev/ttyACM0 PORTNAME`.
- **Phones** with USB host: set the app to a USB or serial KISS TNC. [Callstone](https://github.com/Fede-26/callstone) can do it.

Only one program at a time can open the port. To save power, turn the radio part of the chip off:

```sh
tools/tnc.py PORT mode=usb restart
```
