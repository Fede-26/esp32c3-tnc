#include "kiss.h"

enum { FEND = 0xC0, FESC = 0xDB, TFEND = 0xDC, TFESC = 0xDD };

bool kiss_rx(kiss_rx_t *rx, uint8_t byte)
{
    if (rx->ready) {
        rx->ready = false;
        rx->size = 0;
    }
    if (byte == FEND) {
        rx->ready = rx->inside && !rx->broken && !rx->escaped && rx->size > 0;
        rx->inside = true;
        rx->broken = rx->escaped = false;
        if (rx->ready) return true;
        rx->size = 0;
        return false;
    }
    if (!rx->inside) return false;
    if (byte == FESC && !rx->escaped) {
        rx->escaped = true;
        return false;
    }
    if (rx->escaped) {
        rx->escaped = false;
        if (byte != TFEND && byte != TFESC) rx->broken = true;
        byte = byte == TFEND ? FEND : FESC;
    }
    if (rx->size < (int)sizeof rx->data) rx->data[rx->size++] = byte;
    else rx->broken = true;
    return false;
}

int kiss_encode(uint8_t *out, uint8_t command, const uint8_t *data, int size)
{
    int n = 0;
    out[n++] = FEND;
    out[n++] = command;
    for (int i = 0; i < size; i++) {
        if (data[i] == FEND || data[i] == FESC) {
            out[n++] = FESC;
            out[n++] = data[i] == FEND ? TFEND : TFESC;
        } else {
            out[n++] = data[i];
        }
    }
    out[n++] = FEND;
    return n;
}
