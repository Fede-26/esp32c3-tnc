#include "hdlc.h"
#include <stdlib.h>
#include <string.h>

#define FLAG 0x7E

uint16_t hdlc_checksum(const uint8_t *data, int size)
{
    uint16_t sum = 0xFFFF;
    while (size--) {
        sum ^= *data++;
        for (int i = 0; i < 8; i++) sum = sum & 1 ? sum >> 1 ^ 0x8408 : sum >> 1;
    }
    return ~sum;
}

bool hdlc_plausible(const uint8_t *frame, int size)
{
    int i = 0;
    do {
        if (i + 7 >= size || i >= 70) return false;
        bool ended = false;
        for (int j = 0; j < 6; j++) {
            int c = frame[i + j] >> 1;
            if (frame[i + j] & 1) return false;
            if (c == ' ') ended = true;
            else if (ended || !((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))) return false;
        }
        if (frame[i] == ' ' << 1) return false;
        i += 7;
    } while (!(frame[i - 1] & 1));
    // Unnumbered information without a protocol above it: what APRS uses.
    return i >= 14 && i + 1 < size && frame[i] == 0x03 && frame[i + 1] == 0xF0;
}

void hdlc_rx_init(hdlc_rx_t *rx, hdlc_found_t found, void *context, bool repair)
{
    memset(rx, 0, sizeof *rx);
    rx->found = found;
    rx->context = context;
    rx->repair = repair;
}

static bool right(const uint8_t *data, int size)
{
    return size >= HDLC_LEAST + 2 && hdlc_checksum(data, size - 2) == (data[size - 2] | data[size - 1] << 8);
}

/** Bits between two flags to bytes, without the stuffed zeros. Returns the size, or 0 if they cannot be a frame. */
typedef struct {
    int ones, bits, size;
    uint8_t byte;
} unstuff_t;

static bool unstuff(unstuff_t *u, uint8_t *out, bool one)
{
    if (!one && u->ones == 5) {
        u->ones = 0;
        return true;
    }
    if (one && ++u->ones > 5) return false;
    if (!one) u->ones = 0;
    u->byte = u->byte >> 1 | one << 7;
    if (++u->bits == 8) {
        if (u->size == HDLC_MOST + 2) return false;
        out[u->size++] = u->byte;
        u->bits = 0;
    }
    return true;
}

/** The frame in the saved tones, with the tones at [a] and [b] turned around. */
static int reread(const hdlc_rx_t *rx, uint8_t *out, int a, int b)
{
    unstuff_t u = {0};
    // The first tone ends one flag, and the last 8 are the next one.
    for (int i = 1; i < rx->count - 8; i++) {
        bool now = (rx->tones[i] > 0) ^ (i == a || i == b);
        bool before = (rx->tones[i - 1] > 0) ^ (i - 1 == a || i - 1 == b);
        if (!unstuff(&u, out, now == before)) return 0;
    }
    return u.bits ? 0 : u.size;
}

#define DOUBTS 8
#define WEAK 4  // of 32, the usual strength of a tone
#define MANY 12

/**
 * The checksum is wrong. Turns around the least certain tones, one or two at a time, until it is right. A wrong frame
 * passes one test in 65536, so there are few tests, and what comes out must look like APRS.
 */
static void repair(hdlc_rx_t *rx)
{
    int doubt[DOUBTS], doubts = 0, weak = 0;
    uint8_t data[HDLC_MOST + 2];

    if (rx->count < (HDLC_LEAST + 2) * 8 + 8 || rx->count >= HDLC_TONES) return;
    for (int i = 1; i < rx->count - 8; i++) {
        int sure = abs(rx->tones[i]), j;
        // Beyond hope, and each test is a chance to accept a wrong frame.
        if (sure < WEAK && ++weak > MANY) return;
        if (doubts == DOUBTS && sure >= abs(rx->tones[doubt[DOUBTS - 1]])) continue;
        if (doubts < DOUBTS) doubts++;
        for (j = doubts - 1; j > 0 && sure < abs(rx->tones[doubt[j - 1]]); j--) doubt[j] = doubt[j - 1];
        doubt[j] = i;
    }
    for (int two = 0; two < 2; two++)
        for (int a = 0; a < doubts; a++)
            for (int b = two ? a + 1 : a; b < (two ? doubts : a + 1); b++) {
                int size = reread(rx, data, doubt[a], doubt[b]);
                if (right(data, size) && hdlc_plausible(data, size - 2)) {
                    rx->found(rx->context, data, size - 2, FRAME_REPAIRED, two + 1);
                    return;
                }
            }
}

/** A repaired block holds the flags too. */
static void finish_block(hdlc_rx_t *rx)
{
    int fixed = fx25_correct(rx->mode, rx->block);
    if (fixed < 0) return;
    unstuff_t u = {0};
    uint8_t data[HDLC_MOST + 2];
    int i = 0;
    while (i < rx->mode->data && rx->block[i] == FLAG) i++;
    for (i *= 8; i < rx->mode->data * 8; i++)
        // The closing flag has six ones in a row.
        if (!unstuff(&u, data, rx->block[i / 8] >> i % 8 & 1)) break;
    if (right(data, u.size)) rx->found(rx->context, data, u.size - 2, FRAME_FX25, fixed);
}

void hdlc_rx(hdlc_rx_t *rx, int8_t tone)
{
    bool mark = tone > 0, one = mark == rx->last;
    rx->last = mark;

    rx->recent = rx->recent >> 1 | (uint64_t)one << 63;
    if (rx->mode) {
        int i = rx->got++;
        rx->block[i / 8] = rx->block[i / 8] >> 1 | one << 7;
        if (rx->got == (rx->mode->data + rx->mode->check) * 8) {
            finish_block(rx);
            rx->mode = NULL;
        }
    } else if ((rx->mode = fx25_match(rx->recent))) {
        rx->got = 0;
    }

    if (rx->count < HDLC_TONES) rx->tones[rx->count++] = tone;
    rx->pattern = rx->pattern >> 1 | one << 7;
    if (rx->pattern == FLAG) {
        if (rx->inside) {
            // The first seven bits of the flag looked like content.
            if (rx->bits == 7 && right(rx->data, rx->size)) rx->found(rx->context, rx->data, rx->size - 2, FRAME_PLAIN, 0);
            else if (rx->repair) repair(rx);
        }
        rx->inside = true;
        rx->size = rx->bits = 0;
        rx->tones[0] = tone;
        rx->count = 1;
        return;
    }
    // Seven in a row: noise, or a wrong tone. The saved tones go on, to repair it at the next flag.
    if ((rx->pattern & 0xFE) == 0xFE) {
        rx->bits = 0, rx->size = -1;
        if (!rx->repair) rx->inside = false;
    }
    if (!rx->inside || rx->size < 0 || (rx->pattern & 0xFC) == 0x7C) return;
    rx->byte = rx->byte >> 1 | one << 7;
    if (++rx->bits == 8) {
        rx->bits = 0;
        if (rx->size < HDLC_MOST + 2) rx->data[rx->size++] = rx->byte;
        else rx->size = -1;
    }
}

static void put(hdlc_tx_t *tx, bool one)
{
    if (tx->size < tx->room) {
        uint8_t *byte = &tx->bytes[tx->size / 8], bit = 1 << tx->size % 8;
        *byte = one ? *byte | bit : *byte & ~bit;
    }
    tx->size++;
}

static void put_bytes(hdlc_tx_t *tx, const uint8_t *data, int size)
{
    for (int i = 0; i < size * 8; i++) put(tx, data[i / 8] >> i % 8 & 1);
}

void hdlc_flags(hdlc_tx_t *tx, int count)
{
    static const uint8_t flag = FLAG;
    while (count-- > 0) put_bytes(tx, &flag, 1);
}

static void stuffed(hdlc_tx_t *tx, const uint8_t *frame, int size)
{
    uint16_t sum = hdlc_checksum(frame, size);
    int ones = 0;
    for (int i = 0; i < (size + 2) * 8; i++) {
        int byte = i < size * 8 ? frame[i / 8] : sum >> (i / 8 - size) * 8;
        bool one = byte >> i % 8 & 1;
        put(tx, one);
        ones = one ? ones + 1 : 0;
        if (ones == 5) {
            put(tx, false);
            ones = 0;
        }
    }
}

void hdlc_frame(hdlc_tx_t *tx, const uint8_t *frame, int size, int check)
{
    uint8_t block[FX25_BLOCK];
    hdlc_tx_t inner = {block, sizeof block * 8, 0};
    const fx25_mode_t *mode = NULL;

    if (check) {
        hdlc_flags(&inner, 1);
        stuffed(&inner, frame, size);
        hdlc_flags(&inner, 1);
        mode = fx25_choose((inner.size + 7) / 8, check);
    }
    if (!mode) { // also when the frame is too long for a block
        stuffed(tx, frame, size);
        hdlc_flags(tx, 1);
        return;
    }
    for (int i = 0; inner.size < mode->data * 8; i++) put(&inner, FLAG >> i % 8 & 1);
    fx25_encode(mode, block);
    for (int i = 0; i < 64; i++) put(tx, mode->tag >> i & 1);
    put_bytes(tx, block, mode->data + mode->check);
    hdlc_flags(tx, 1);
}
