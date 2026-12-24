# Parts by others

- **Font** in `main/font.c`: the "classic" 5x7 font of [Adafruit GFX](https://github.com/adafruit/Adafruit-GFX-Library), BSD licence, in the file.
- **Start sequence of the display** in `main/display.c`: after `u8x8_d_ssd1306_72x40.c` of [U8g2](https://github.com/olikraus/u8g2), BSD 2-Clause, Copyright (c) 2019 olikraus@gmail.com.
- **Correlation tags of FX.25** in `components/modem/fx25.c`: from the specification by Stensat Group, 2006.
- **[ESP-IDF](https://github.com/espressif/esp-idf)** and [Apache NimBLE](https://github.com/apache/mynewt-nimble), Apache 2.0, are part of the firmware file but not of this repository.
- The circuit started from [pico_tnc](https://github.com/amedes/pico_tnc) by JN1DFF, which also works with it on a Raspberry Pi Pico. Our [fork](https://github.com/Fede-26/pico_tnc) has the same circuit.
