# Connect a phone over Bluetooth

Bluetooth is the standard mode. It was developed for [Callstone](https://github.com/Fede-26/callstone), an APRS app for Android. Any other app must support KISS over Bluetooth Low Energy with the
[common profile](https://github.com/hessu/aprs-specs/blob/master/BLE-KISS-API.md). Apps for classic Bluetooth, such as [APRSdroid](https://github.com/ge0rg/aprsdroid), do not find the TNC: this chip has no classic
Bluetooth. Use them [over USB](connect-over-usb.md) or [over Wi-Fi](connect-over-wifi.md).

1. If the first line of the display does not say `BLE`, choose `BLE` in the [menu](../reference/display.md#menu): hold **BOOT** for a second to open it, and
   again to change `Connection`. Then press briefly until `Save`, and hold.
2. In the app choose Bluetooth or BLE. If it shows a list, take the name on the display, such as `TNC-1A2B`.
3. The phone asks for a code, and the display shows it. Enter it within 30 seconds. The phone remembers the TNC after that.
4. The display changes from `--` to `ON`.

With [Callstone](https://github.com/Fede-26/callstone): **Connections**, **Radio connection**, **Bluetooth**, then turn on **Receive**.

The TNC accepts one phone at a time.

## Pair again

If you deleted the TNC on the phone, just connect again. To make the TNC forget all phones:

```sh
tools/tnc.py PORT forget
```

Then delete the TNC in the Bluetooth settings of each phone too. A phone that keeps the old key cannot connect.

## Without a code

An app or a phone that cannot pair needs this:

```sh
tools/tnc.py PORT pairing=0 restart
```

Then anyone near can transmit with your radio. Read [who can use your radio](../explanation/security.md) first.
