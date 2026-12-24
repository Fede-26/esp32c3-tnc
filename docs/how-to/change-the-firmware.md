# Change the firmware

## Run the tests

The modem, KISS, the TCP server and the pages of the display also run on a computer, without a board:

```sh
tests/run.sh
```

It needs a C compiler and takes about 10 seconds. The tests stop at undefined behaviour and at wrong memory accesses.

## See the display without a board

```sh
cc -Imain tools/preview.c main/screen.c main/font.c -o preview && ./preview > pages.pbm
```

## Build and write

```sh
idf.py build
idf.py -p PORT flash
tools/tnc.py PORT test status
```

`load` tells how much of the processor the modem uses. Keep it below 60 %, because Wi-Fi needs the rest.

The firmware writes no messages to USB, where KISS runs. To read them, take the lines with `CONSOLE` and `LOG_LEVEL_NONE` out of `sdkconfig.defaults`, add
`CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=y`, delete `sdkconfig` and build again.

## Use another board

Change the pins in `main/board.h`. The audio input must be GPIO 0 to 4, because only these reach the converter that works together with Wi-Fi. Avoid 2, 8 and 9, which the chip reads
at the start.

## One file for others

```sh
idf.py merge-bin
```

Others write it without ESP-IDF: `esptool --chip esp32c3 write-flash 0 merged-binary.bin`. This also erases the saved settings.
