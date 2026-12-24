# Protocols

## KISS

[KISS](http://www.ax25.net/kiss.aspx) on every connection, with port 0 only.

| Command            | Use                                                              |
| ------------------ | ---------------------------------------------------------------- |
| 0 Data             | A frame without checksum, 15 to 330 bytes                        |
| 1 TXDELAY          | As `delay`, until the restart                                    |
| 2 P                | As `persistence`, until the restart                              |
| 3 SlotTime         | As `slot`, until the restart                                     |
| 4 TXtail           | Skipped                                                          |
| 5 FullDuplex       | Other than 0: transmits without waiting for a free channel       |
| 6 SetHardware      | Text with a [setting or a command](settings.md). Only over USB. The answer has the same command number |
| 15 Return          | Skipped: the TNC always speaks KISS                              |

A frame that arrives while the transmit queue is full is lost. The queue holds 4 kB.

## Bluetooth Low Energy

The [BLE KISS API](https://github.com/hessu/aprs-specs/blob/master/BLE-KISS-API.md).

| What             | UUID                                   | Properties               |
| ---------------- | -------------------------------------- | ------------------------ |
| Service          | `00000001-ba2a-46c9-ae49-01b0961f68bb` | In the advertisement     |
| To the TNC       | `00000002-ba2a-46c9-ae49-01b0961f68bb` | Write, with or without response |
| From the TNC     | `00000003-ba2a-46c9-ae49-01b0961f68bb` | Notify, read (empty)     |

KISS frames can be split anywhere. The TNC accepts packets of up to 247 bytes (MTU). With `pairing=1` each characteristic needs an encrypted connection that was paired with
the code. The TNC only accepts LE Secure Connections, which exist since Bluetooth 4.2.

## TCP

KISS on port 8001, at most three programs. The TNC disconnects a program that does not read, and one that vanished after about a minute.

## Radio

| What       | Value                                                                              |
| ---------- | ---------------------------------------------------------------------------------- |
| Modulation | AFSK Bell 202, 1200 baud, 1200 and 2200 Hz, NRZI                                   |
| Frames     | AX.25 with CRC-16. Repaired ones only if they are UI frames without layer 3 and with valid callsigns |
| FX.25      | [FX.25](https://en.wikipedia.org/wiki/FX.25_Forward_Error_Correction), tags 0x01 to 0x0B: 16, 32 or 64 check bytes for blocks of 32 to 239 bytes |

A frame that does not fit in an FX.25 block leaves as plain AX.25.
