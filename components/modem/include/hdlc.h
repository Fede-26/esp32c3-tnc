#pragma once
/* Frames to bits and back: flags, stuffed zeros, checksum, and FX.25 blocks. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "fx25.h"

/** An AX.25 frame without the checksum: 10 addresses, type, protocol and 256 bytes of content. */
#define HDLC_MOST 330
#define HDLC_LEAST 15
/** Tones of the longest frame, with stuffed zeros and both flags. */
#define HDLC_TONES (((HDLC_MOST + 2) * 8 * 6 + 4) / 5 + 16)

uint16_t hdlc_checksum(const uint8_t *data, int size);

/** Whether this looks like AX.25: addresses that can exist and, for APRS, the usual type and protocol. */
bool hdlc_plausible(const uint8_t *frame, int size);

typedef enum { FRAME_PLAIN, FRAME_REPAIRED, FRAME_FX25 } hdlc_how_t;

/** [fixed] counts the repaired tones or bytes. */
typedef void (*hdlc_found_t)(void *context, const uint8_t *frame, int size, hdlc_how_t how, int fixed);

typedef struct {
    hdlc_found_t found;
    void *context;
    bool repair;
    // Plain frames.
    bool last, inside;
    uint8_t pattern, byte, bits;
    int size;
    uint8_t data[HDLC_MOST + 2];
    // The tones since the last flag, above zero for mark. The further from zero, the surer.
    int8_t tones[HDLC_TONES];
    int count;
    // FX.25.
    uint64_t recent;
    const fx25_mode_t *mode;
    int got;
    uint8_t block[FX25_BLOCK];
} hdlc_rx_t;

void hdlc_rx_init(hdlc_rx_t *rx, hdlc_found_t found, void *context, bool repair);
/** The next tone, above zero for mark. */
void hdlc_rx(hdlc_rx_t *rx, int8_t tone);

/** Bits to send, before they become changes of tone. The lowest bit of each byte goes first. */
typedef struct {
    uint8_t *bytes;
    int room; // in bits
    int size; // in bits, above [room] if they did not fit
} hdlc_tx_t;

void hdlc_flags(hdlc_tx_t *tx, int count);
/** One frame, without the flags before it and with one after it. [check]: bytes of FX.25, 0 for none. */
void hdlc_frame(hdlc_tx_t *tx, const uint8_t *frame, int size, int check);
