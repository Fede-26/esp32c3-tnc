#include "fx25.h"
#include <stddef.h>
#include <string.h>

#define MOST_CHECK 64
#define WRONG_TAG_BITS 8 // the tags differ in many more

/* From the FX.25 specification, Stensat Group, 2006. A tag travels with its lowest bit first. */
static const fx25_mode_t modes[] = {
    {0xB74DB7DF8A532F3E, 239, 16}, {0x26FF60A600CC8FDE, 128, 16}, {0xC7DC0508F3D9B09E, 64, 16},
    {0x8F056EB4369660EE, 32, 16},  {0x6E260B1AC5835FAE, 223, 32}, {0xFF94DC634F1CFF4E, 128, 32},
    {0x1EB7B9CDBC09C00E, 64, 32},  {0xDBF869BD2DBB1776, 32, 32},  {0x3ADB0C13DEAE2836, 191, 64},
    {0xAB69DB6A543188D6, 128, 64}, {0x4A4ABEC4A724B796, 64, 64},
};
#define MODES (int)(sizeof modes / sizeof *modes)

const fx25_mode_t *fx25_match(uint64_t bits)
{
    for (int i = 0; i < MODES; i++) {
        uint64_t wrong = bits ^ modes[i].tag;
        // One half of random bits is wrong: this stops after a few steps.
        int n = 0;
        while (wrong && n <= WRONG_TAG_BITS) wrong &= wrong - 1, n++;
        if (n <= WRONG_TAG_BITS) return &modes[i];
    }
    return NULL;
}

const fx25_mode_t *fx25_choose(int data, int check)
{
    const fx25_mode_t *best = NULL;
    for (int i = 0; i < MODES; i++)
        if (modes[i].check == check && modes[i].data >= data && (!best || modes[i].data < best->data)) best = &modes[i];
    return best;
}

/* The field with 256 elements, polynomial 0x11D. Powers twice in a row, to add two logarithms without a remainder. */
static uint8_t power[510], logarithm[256];

static void tables(void)
{
    if (power[0]) return;
    int x = 1;
    for (int i = 0; i < 255; i++) {
        power[i] = power[i + 255] = x;
        logarithm[x] = i;
        x <<= 1;
        if (x & 0x100) x ^= 0x11D;
    }
}

static inline uint8_t times(uint8_t a, uint8_t b)
{
    return a && b ? power[logarithm[a] + logarithm[b]] : 0;
}

/** The place of a byte in the full block of 255: zeros that nobody sends fill the space between data and check. */
static inline int exponent(const fx25_mode_t *mode, int i)
{
    return i < mode->data ? 254 - i : mode->data + mode->check - 1 - i;
}

void fx25_encode(const fx25_mode_t *mode, uint8_t *block)
{
    int n = mode->check;
    uint8_t generator[MOST_CHECK + 1] = {1}; // the highest power first
    uint8_t rest[MOST_CHECK] = {0};

    tables();
    for (int root = 1; root <= n; root++)
        for (int j = root; j > 0; j--) generator[j] ^= times(generator[j - 1], power[root]);
    for (int i = 0; i < 255 - n; i++) {
        uint8_t feedback = (i < mode->data ? block[i] : 0) ^ rest[0];
        memmove(rest, rest + 1, n - 1);
        rest[n - 1] = 0;
        if (feedback)
            for (int j = 0; j < n; j++) rest[j] ^= times(generator[j + 1], feedback);
    }
    memcpy(block + mode->data, rest, n);
}

int fx25_correct(const fx25_mode_t *mode, uint8_t *block)
{
    int n = mode->check, size = mode->data + n;
    uint8_t syndrome[MOST_CHECK], any = 0;

    tables();
    for (int j = 0; j < n; j++) {
        uint8_t sum = 0;
        for (int i = 0; i < size; i++) {
            sum = times(sum, power[j + 1]) ^ block[i];
            // Skip the zeros between data and check at once.
            if (i == mode->data - 1 && sum) sum = power[(logarithm[sum] + (255 - size) * (j + 1)) % 255];
        }
        any |= syndrome[j] = sum;
    }
    if (!any) return 0;

    // Berlekamp-Massey: the polynomial whose roots are the places of the wrong bytes.
    uint8_t locator[MOST_CHECK + 1] = {1}, before[MOST_CHECK + 1] = {1}, copy[MOST_CHECK + 1];
    int wrong = 0, gap = 1;
    uint8_t scale = 1;
    for (int j = 0; j < n; j++) {
        uint8_t error = syndrome[j];
        for (int i = 1; i <= wrong; i++) error ^= times(locator[i], syndrome[j - i]);
        if (!error) {
            gap++;
            continue;
        }
        uint8_t factor = power[logarithm[error] + 255 - logarithm[scale]];
        bool longer = 2 * wrong <= j;
        if (longer) memcpy(copy, locator, sizeof copy);
        for (int i = gap; i <= n; i++) locator[i] ^= times(factor, before[i - gap]);
        if (longer) {
            wrong = j + 1 - wrong;
            memcpy(before, copy, sizeof before);
            scale = error;
            gap = 1;
        } else {
            gap++;
        }
    }
    if (wrong > n / 2) return -1;

    uint8_t evaluator[MOST_CHECK];
    for (int i = 0; i < n; i++) {
        evaluator[i] = syndrome[i];
        for (int j = 1; j <= wrong && j <= i; j++) evaluator[i] ^= times(locator[j], syndrome[i - j]);
    }

    // Try every place that was sent. A root elsewhere means that the block is beyond repair.
    uint8_t place[MOST_CHECK / 2], value[MOST_CHECK / 2];
    int found = 0;
    for (int i = 0; i < size && found < wrong; i++) {
        int inverse = (255 - exponent(mode, i)) % 255;
        uint8_t sum = 0, slope = 0, top = 0;
        for (int j = wrong; j >= 0; j--) sum = times(sum, power[inverse]) ^ locator[j];
        if (sum) continue;
        for (int j = 1; j <= wrong; j += 2) slope ^= times(locator[j], power[inverse * (j - 1) % 255]);
        for (int j = n - 1; j >= 0; j--) top = times(top, power[inverse]) ^ evaluator[j];
        if (!slope) return -1;
        place[found] = i;
        value[found++] = top ? power[logarithm[top] + 255 - logarithm[slope]] : 0;
    }
    if (found < wrong) return -1;
    for (int i = 0; i < found; i++) block[place[i]] ^= value[i];
    return found;
}
