// Frames to sound and back: clean, quiet, unequal tones, noise, clicks, FX.25, and noise alone.
#include "afsk.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static afsk_rx_t rx;
static uint8_t frame[HDLC_MOST];
static int size, right, wrong, repaired, corrected, failures;

static void found(void *context, const uint8_t *data, int n, hdlc_how_t how, int fixed)
{
    (void)context, (void)fixed;
    bool same = n == size && !memcmp(data, frame, n);
    right += same;
    wrong += !same;
    repaired += how == FRAME_REPAIRED;
    corrected += how == FRAME_FX25;
}

static double gauss(void)
{
    return sqrt(-2 * log((rand() + 1.) / (RAND_MAX + 2.))) * cos(2 * M_PI * rand() / RAND_MAX);
}

static void make(int content)
{
    static const char *calls[] = {"APRS  ", "N0CALL", "WIDE1 "};
    size = 0;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 6; j++) frame[size++] = calls[i][j] << 1;
        frame[size++] = 0x60 | i << 1 | (i == 2);
    }
    frame[size++] = 0x03;
    frame[size++] = 0xF0;
    while (content--) frame[size++] = rand();
}

typedef struct {
    const char *name;
    int content, level, check;
    double space, noise;
    int gap; // samples without sound in each frame
    int least;
} test_t;

static void run(const test_t *t)
{
    static uint8_t bytes[2000];
    static int16_t sound[40000];
    srand(1);
    right = wrong = repaired = corrected = 0;
    afsk_rx_init(&rx, found, NULL, true);
    for (int n = 0; n < 100; n++) {
        make(t->content);
        hdlc_tx_t bits = {bytes, sizeof bytes * 8, 0};
        afsk_tx_t tx;
        hdlc_flags(&bits, 25);
        hdlc_frame(&bits, frame, size, t->check);
        hdlc_flags(&bits, 2);
        afsk_tx_init(&tx, &bits, AFSK_RATE, t->level);
        int count = 0, hole = 0;
        while (true) {
            bool mark = tx.mark;
            if (!afsk_tx(&tx, sound + count, 1)) break;
            (void)mark;
            sound[count] = lrint(sound[count] * (tx.mark ? 1 : t->space) + gauss() * t->noise * t->level);
            count++;
        }
        if (t->gap) hole = 8000 + rand() % 2000;
        for (int i = 0; i < t->gap; i++) sound[hole + i] = lrint(gauss() * 0.1 * t->level);
        afsk_rx(&rx, sound, count);
        memset(sound, 0, sizeof *sound * 700);
        afsk_rx(&rx, sound, 700);
    }
    bool ok = right >= t->least && right <= 100 && !wrong && (!t->gap || !t->check || corrected);
    printf("%s %s: %d of 100, %d repaired, %d by FX.25, %d wrong\n", ok ? "ok  " : "FAIL", t->name, right, repaired, corrected, wrong);
    failures += !ok;
}

/** Without an argument everything runs. "sound" or "noise" choose one half, so that both can run at the same time. */
int main(int count, char **arguments)
{
    bool sound = count < 2 || !strcmp(arguments[1], "sound"), noise = count < 2 || !strcmp(arguments[1], "noise");
    static const test_t tests[] = {
        {"clean", 80, 4000, 0, 1, 0, 0, 100},
        {"the longest frame", 256, 4000, 0, 1, 0, 0, 100},
        {"loud", 80, 8191, 0, 1, 0, 0, 100},
        {"quiet", 80, 60, 0, 1, 0, 0, 100},
        {"noisy", 80, 3000, 0, 1, 0.3, 0, 98},
        {"2200 Hz 9 dB weaker", 80, 4000, 0, 0.35, 0.1, 0, 98},
        {"2200 Hz 9 dB stronger", 80, 1500, 0, 2.8, 0.2, 0, 98},
        {"FX.25", 80, 4000, 16, 1, 0, 0, 100},
        {"a hole of 25 ms, without FX.25", 80, 4000, 0, 1, 0, 330, 0},
        {"a hole of 25 ms, with FX.25", 80, 4000, 16, 1, 0, 330, 95},
        {"a frame too long for FX.25", 256, 4000, 64, 1, 0, 0, 100},
    };
    for (unsigned i = 0; sound && i < sizeof tests / sizeof *tests; i++) run(&tests[i]);

    size = right = wrong = 0;
    afsk_rx_init(&rx, found, NULL, true);
    for (int i = 0; noise && i < AFSK_RATE * 300; i++) {
        int16_t sample = lrint(gauss() * 1500);
        afsk_rx(&rx, &sample, 1);
    }
    if (noise) printf("%s five minutes of noise: %d frames\n", wrong ? "FAIL" : "ok  ", wrong);
    return failures || wrong;
}
