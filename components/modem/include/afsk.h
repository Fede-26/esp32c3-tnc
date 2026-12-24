#pragma once
/* Bell 202 at 1200 baud: 1200 Hz for mark and 2200 Hz for space. Integers only. */
#include "hdlc.h"

/** 11 samples for each symbol: both tones then repeat after a whole number of samples. */
#define AFSK_RATE 13200
#define AFSK_SLICERS 8
#define AFSK_BAND 41
#define AFSK_LOW 31

typedef struct {
    int gain;
    uint32_t phase;
    int before;
    uint16_t punctual;
    uint8_t quiet;
    bool locked;
    hdlc_rx_t hdlc;
} afsk_slicer_t;

/** The filters. One path cuts clicks down first and the other does not: a strong sound outside the tones misleads the cut. */
typedef struct {
    int16_t input[AFSK_BAND * 2], mixed[4][AFSK_LOW * 2];
    int loudness;
    afsk_slicer_t slicers[AFSK_SLICERS];
} afsk_path_t;

typedef struct {
    int band_taps[AFSK_BAND], low_taps[AFSK_LOW];
    int input_at, mixed_at, mark_at, space_at;
    int slow, average;
    uint32_t clock;
    afsk_path_t paths[2];
    hdlc_found_t found;
    void *context;
    struct {
        uint16_t sum;
        int size;
        uint32_t at;
    } latest[4];
    int latest_at;
} afsk_rx_t;

/** [repair]: look for one or two wrong tones when the checksum fails. */
void afsk_rx_init(afsk_rx_t *rx, hdlc_found_t found, void *context, bool repair);
/** Samples around zero, up to 8191. */
void afsk_rx(afsk_rx_t *rx, const int16_t *samples, int count);
/** Whether someone is transmitting data. */
bool afsk_busy(const afsk_rx_t *rx);

/** Turns the bits of [hdlc_tx_t] into sound at any rate. */
typedef struct {
    const uint8_t *bytes;
    int size, at;
    int rate, level;
    uint32_t phase, clock;
    bool mark;
} afsk_tx_t;

/** [level]: the peak, up to 32767. */
void afsk_tx_init(afsk_tx_t *tx, const hdlc_tx_t *bits, int rate, int level);
/** Writes up to [count] samples and returns how many. Less than [count] at the end. */
int afsk_tx(afsk_tx_t *tx, int16_t *samples, int count);
