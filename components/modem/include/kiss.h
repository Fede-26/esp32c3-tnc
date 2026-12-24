#pragma once
/* KISS: frames and settings in a stream of bytes. http://www.ax25.net/kiss.aspx */
#include <stdbool.h>
#include <stdint.h>
#include "hdlc.h"

enum { KISS_DATA, KISS_DELAY, KISS_PERSISTENCE, KISS_SLOT, KISS_TAIL, KISS_DUPLEX, KISS_HARDWARE, KISS_RETURN = 15 };

/** The largest result of [kiss_encode] for [size] bytes. */
#define KISS_ROOM(size) ((size) * 2 + 3)

typedef struct {
    int size;
    bool inside, escaped, broken, ready;
    uint8_t data[HDLC_MOST + 1];
} kiss_rx_t;

/** The next byte. True when [data] holds a whole command: its first byte, then [size] - 1 more. */
bool kiss_rx(kiss_rx_t *rx, uint8_t byte);
int kiss_encode(uint8_t *out, uint8_t command, const uint8_t *data, int size);
