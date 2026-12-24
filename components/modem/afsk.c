#include "afsk.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/* What a frame needs around the two tones, and what each tone needs. Wider ones let more noise in. */
#define BAND_LOW 800
#define BAND_HIGH 2600
#define TONE_WIDTH 660
#define SYMBOL (AFSK_RATE / 1200)
#define SPACE_TURN (AFSK_RATE / 2200)

/** One turn of each reference tone. */
static int16_t mark_wave[SYMBOL][2], space_wave[SPACE_TURN][2];
static int16_t sine[256];

static void waves(void)
{
    if (sine[64]) return;
    for (int i = 0; i < SYMBOL; i++) {
        mark_wave[i][0] = lrint(32767 * cos(2 * M_PI * i / SYMBOL));
        mark_wave[i][1] = lrint(32767 * sin(2 * M_PI * i / SYMBOL));
    }
    for (int i = 0; i < SPACE_TURN; i++) {
        space_wave[i][0] = lrint(32767 * cos(2 * M_PI * i / SPACE_TURN));
        space_wave[i][1] = lrint(32767 * sin(2 * M_PI * i / SPACE_TURN));
    }
    for (int i = 0; i < 256; i++) sine[i] = lrint(32767 * sin(2 * M_PI * i / 256));
}

static double sinc(double distance, double cut)
{
    return distance == 0 ? 2 * cut : sin(2 * M_PI * cut * distance) / (M_PI * distance);
}

static void design(int *taps, int size, double from, double to)
{
    for (int i = 0; i < size; i++) {
        double x = i - (size - 1) / 2.0, window = 0.54 - 0.46 * cos(2 * M_PI * i / (size - 1));
        taps[i] = lrint(32768 * window * (sinc(x, to / AFSK_RATE) - (from ? sinc(x, from / AFSK_RATE) : 0)));
    }
}

/** Several slicers find the same frame at about the same time, and FX.25 finds it again after its check bytes. */
static void found(void *context, const uint8_t *frame, int size, hdlc_how_t how, int fixed)
{
    afsk_rx_t *rx = context;
    uint16_t sum = hdlc_checksum(frame, size);
    uint32_t window = how == FRAME_FX25 ? AFSK_RATE * 2 : AFSK_RATE / 10;
    for (int i = 0; i < 4; i++)
        if (rx->latest[i].size == size && rx->latest[i].sum == sum && rx->clock - rx->latest[i].at < window) return;
    rx->latest[rx->latest_at].size = size;
    rx->latest[rx->latest_at].sum = sum;
    rx->latest[rx->latest_at].at = rx->clock;
    rx->latest_at = (rx->latest_at + 1) % 4;
    rx->found(rx->context, frame, size, how, fixed);
}

void afsk_rx_init(afsk_rx_t *rx, hdlc_found_t on_found, void *context, bool repair)
{
    waves();
    memset(rx, 0, sizeof *rx);
    rx->found = on_found;
    rx->context = context;
    design(rx->band_taps, AFSK_BAND, BAND_LOW, BAND_HIGH);
    design(rx->low_taps, AFSK_LOW, 0, TONE_WIDTH);
    // Radios change the balance of the two tones in many ways. Each slicer expects another one, from 0.4 to 4 times.
    for (int p = 0; p < 2; p++)
        for (int i = 0; i < AFSK_SLICERS; i++) {
            rx->paths[p].slicers[i].gain = lrint(1024 * 0.4 * pow(10, i / (AFSK_SLICERS - 1.0)));
            hdlc_rx_init(&rx->paths[p].slicers[i].hdlc, found, rx, repair);
        }
}

/** Cuts clicks down to little more than the tones: one click rings in the filters for symbols. */
static int tame(afsk_rx_t *rx, int value)
{
    int limit = (rx->average >> 8) * 13 / 10 + 64, size = abs(value);
    int counted = size > limit * 2 ? limit * 2 : size;
    rx->average += (counted * 256 - rx->average) >> 9;
    return size > limit ? (value > 0 ? limit : -limit) : value;
}

static inline int filter(const int *taps, const int16_t *memory, int size)
{
    int sum = 0;
    // The chip spends more time on the loop than on the sum.
#pragma GCC unroll 8
    for (int i = 0; i < size; i++) sum += taps[i] * memory[i];
    return sum >> 15;
}

static int root(uint32_t x)
{
    uint32_t result = 0, bit = 1u << 30;
    while (bit > x) bit >>= 2;
    for (; bit; bit >>= 2) {
        if (x >= result + bit) {
            x -= result + bit;
            result = (result >> 1) + bit;
        } else {
            result >>= 1;
        }
    }
    return result;
}

#define STEP (uint32_t)((1ull << 32) / SYMBOL)

/** Decides between mark and space, and follows the clock of the sender. The phase wraps in the middle of a symbol. */
static void slice(afsk_slicer_t *s, int value, int loudness)
{
    uint32_t phase = s->phase + STEP;
    if ((phase ^ 0x80000000) < STEP) {
        int sure = value * 32 / (loudness + 1);
        hdlc_rx(&s->hdlc, sure > 127 ? 127 : sure < -127 ? -127 : sure ? sure : value > 0 ? 1 : -1);
        // Data never keeps a tone for longer than a flag does.
        if (++s->quiet > 10) {
            s->punctual = 0;
            s->locked = false;
        }
    }
    int span = abs(value) + abs(s->before);
    // A crossing with little sound around it is noise, and would move the clock.
    if ((value > 0) != (s->before > 0) && span > loudness / 16) {
        // How long ago the line between the two samples crossed zero.
        uint32_t late = (uint32_t)(((uint64_t)STEP * abs(value)) / span);
        int32_t error = phase - late;
        s->punctual = s->punctual << 1 | (abs(error) < 1 << 29);
        int good = __builtin_popcount(s->punctual);
        s->locked = good >= (s->locked ? 9 : 13);
        phase = late + error / 4 * 3;
        s->quiet = 0;
    }
    s->phase = phase;
    s->before = value;
}

static void follow(const afsk_rx_t *rx, afsk_path_t *path, int sample)
{
    path->input[rx->input_at] = path->input[rx->input_at + AFSK_BAND] = sample;
    int clean = filter(rx->band_taps, path->input + rx->input_at, AFSK_BAND);

    const int16_t *mark = mark_wave[rx->mark_at], *space = space_wave[rx->space_at];
    int mixed[4] = {clean * mark[0], clean * mark[1], clean * space[0], clean * space[1]}, sum[4], at = rx->mixed_at;
    for (int i = 0; i < 4; i++) {
        path->mixed[i][at] = path->mixed[i][at + AFSK_LOW] = mixed[i] >> 15;
        sum[i] = filter(rx->low_taps, path->mixed[i] + at, AFSK_LOW);
    }
    // Times 4, or quiet audio would lose its last bits in the root.
    int marks = root((sum[0] * sum[0] + sum[1] * sum[1]) * 16), spaces = root((sum[2] * sum[2] + sum[3] * sum[3]) * 16);
    for (int i = 0; i < AFSK_SLICERS; i++) {
        afsk_slicer_t *s = &path->slicers[i];
        slice(s, marks - (spaces * s->gain >> 10), path->loudness >> 6);
    }
    path->loudness += marks + spaces - (path->loudness >> 6);
}

void afsk_rx(afsk_rx_t *rx, const int16_t *samples, int count)
{
    while (count--) {
        rx->clock++;
        rx->input_at = rx->input_at ? rx->input_at - 1 : AFSK_BAND - 1;
        rx->mixed_at = rx->mixed_at ? rx->mixed_at - 1 : AFSK_LOW - 1;
        if (++rx->mark_at == SYMBOL) rx->mark_at = 0;
        if (++rx->space_at == SPACE_TURN) rx->space_at = 0;

        int sample = *samples++;
        rx->slow += (sample * 256 - rx->slow) >> 6;
        int value = sample - (rx->slow >> 8);
        value = value > 16383 ? 16383 : value < -16383 ? -16383 : value;
        follow(rx, &rx->paths[0], value);
        follow(rx, &rx->paths[1], tame(rx, value));
    }
}

bool afsk_busy(const afsk_rx_t *rx)
{
    for (int p = 0; p < 2; p++)
        for (int i = 0; i < AFSK_SLICERS; i++)
            if (rx->paths[p].slicers[i].locked) return true;
    return false;
}

void afsk_tx_init(afsk_tx_t *tx, const hdlc_tx_t *bits, int rate, int level)
{
    waves();
    *tx = (afsk_tx_t){.bytes = bits->bytes, .size = bits->size, .rate = rate, .level = level, .mark = true};
}

int afsk_tx(afsk_tx_t *tx, int16_t *samples, int count)
{
    const uint32_t mark = (1200ull << 32) / tx->rate, space = (2200ull << 32) / tx->rate;
    int n = 0;
    for (; n < count; n++) {
        if (tx->clock < mark || !tx->at) { // a new symbol: the clock wrapped
            if (tx->at == tx->size) break;
            // A zero changes the tone.
            if (!(tx->bytes[tx->at / 8] >> tx->at % 8 & 1)) tx->mark = !tx->mark;
            tx->at++;
        }
        tx->clock += mark;
        tx->phase += tx->mark ? mark : space;
        int a = sine[tx->phase >> 24], b = sine[(uint8_t)((tx->phase >> 24) + 1)];
        samples[n] = (a + ((b - a) * (int)(tx->phase >> 16 & 255) >> 8)) * tx->level >> 15;
    }
    return n;
}
