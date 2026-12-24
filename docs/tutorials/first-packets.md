# Your first packets, without a radio

In this tutorial you put the firmware on a bare board and let the modem decode packets that it made itself. You need no radio and no soldering. It takes
about half an hour, most of it for the download of the tools.

You need:

- an ESP32-C3 board with a 0.42 inch OLED,
- a USB-C cable that carries data,
- a computer with macOS or Linux, [ESP-IDF 6.1](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32c3/get-started/index.html) and
  [uv](https://docs.astral.sh/uv/).

## 1. Find the port

Connect the board and look for its port:

```sh
ls /dev/cu.usbmodem* /dev/ttyACM* 2>/dev/null
```

The rest of this page calls it `PORT`. If the list is empty, hold **BOOT**, press **RST**, release both, and look again.

## 2. Keep a copy of the old program

The board may come with a program that you want back one day:

```sh
esptool --port PORT read-flash 0 0x400000 old-program.bin
```

## 3. Build and write the firmware

In the folder of this project, in a terminal where ESP-IDF is active:

```sh
idf.py -p PORT flash
```

The first build takes some minutes. Then the board restarts, and the display shows `BLE`, `NO AUDIO` and a name such as `TNC-1A2B`. That name is the one of
your board.

## 4. Ask how it is

```sh
tools/tnc.py PORT status
```

You see lines such as these:

```text
name=TNC-1A2B
display=yes
visible=1
load=42 %
lost=0
```

`display=yes` means that the display answers, and `visible=1` that phones can find the TNC over Bluetooth.

## 5. Decode your first packets

```sh
tools/tnc.py PORT test
```

The chip makes the sound of 20 packets, adds noise, and decodes them:

```text
test=20 of 20
wrong=0
```

The sound never leaves the chip, and nothing is transmitted.

## 6. See a packet arrive

Open a second terminal. In the first one, wait for packets:

```sh
tools/tnc.py PORT
```

Stop it with Ctrl+C: only one program at a time can use the port. To see a packet on the display instead, send a made-up one:

```sh
tools/tnc.py PORT sample
```

The last line of the display changes to `N0CALL`. Press **BOOT** briefly, and the next page shows the text of the packet: `>TNC sample`.

You have a working TNC. Next, [build the board](../how-to/build-the-board.md) to give it a radio.
