# Connect over Wi-Fi

Programs connect with KISS over TCP to port 8001, at most three at a time.

## On the network of the TNC

1. Hold **BOOT** for a second to open the [menu](../reference/display.md#menu). Hold it again until `Connection` is `HOTSPOT`. Then press briefly until `Save`, and hold.
2. Press **BOOT** briefly until the display shows a password. Join the network with the name of the TNC and enter it.
3. In your app use the address `192.168.4.1` and the port 8001. In [APRSdroid](https://github.com/ge0rg/aprsdroid) choose the protocol **KISS** and the link **TCP/IP**, and enter `192.168.4.1:8001`.

The phone may complain that this network has no Internet, and may leave it. Tell it to stay.

## On your network

1. Join the network of the TNC as above and open `http://192.168.4.1`.
2. Choose **Existing Wi-Fi network**, enter its name and password, and save. The TNC restarts.
3. Press **BOOT** briefly until the display shows the address. Use it in your app, with the port 8001.

Or over USB:

```sh
tools/tnc.py PORT ssid=NAME password=PASSWORD mode=network restart
```

The chip only knows 2.4 GHz networks. While the display says `Waiting`, the TNC keeps trying.

KISS over TCP has no password: whoever is on that network can transmit with your radio.
