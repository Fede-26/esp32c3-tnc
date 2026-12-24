# Who can use your radio

A TNC transmits what a program tells it to, with your radio and under your responsibility. So the question is who can reach it.

| Connection       | Who can transmit                                                                 |
| ---------------- | -------------------------------------------------------------------------------- |
| USB              | Whoever holds the cable                                                          |
| Bluetooth        | Phones that were paired with the code on the display                             |
| Own network      | Whoever knows the password. Each TNC makes its own at the first start            |
| Your network     | Everyone on that network. KISS over TCP has no password                          |

With `pairing=0` anyone within some tens of metres can transmit over Bluetooth, without a trace. Use it at home, or not at all.

Settings can only change with the button, over USB and on the page of the own network. A program on Bluetooth or TCP cannot reach them.

The TNC does not protect what it stores. Whoever has the board can read the password of your network from its memory.

What goes over the air is public: amateur radio does not allow encryption, and neither does APRS.
