#include "receiver.h"
#include <afsk.h>
#include <esp_adc/adc_cali_scheme.h>
#include <esp_adc/adc_continuous.h>
#include <esp_heap_caps.h>
#include <esp_random.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/stream_buffer.h>
#include <freertos/task.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "board.h"
#include "links.h"
#include "settings.h"

/** The converter is noisy, so it takes several samples for each one that the modem needs. */
#define OVER 4
/** The converter divides 5 MHz by a whole number. 95 comes closest to four times the rate of the modem: 0.3 % too slow. */
#define RATE (5000000 / 95)
#define TAPS 32
#define BLOCK 132 // 10 ms for the modem
#define BYTES (BLOCK * OVER * SOC_ADC_DIGI_RESULT_BYTES)

static adc_continuous_handle_t adc;
static StreamBufferHandle_t audio;
static afsk_rx_t modem;
static volatile bool muted, testing;
static const uint8_t *volatile sample;
static volatile int sample_size;
static volatile volume_t volume;
static volatile int millivolts, middle, load;
static volatile unsigned lost, plain, repaired, corrected, samples;
/** Millivolts for 1000 steps of the converter. */
static int scale = 700;

static void found(void *context, const uint8_t *frame, int size, hdlc_how_t how, int fixed)
{
    if (how == FRAME_PLAIN) plain++;
    else if (how == FRAME_REPAIRED) repaired++;
    else corrected++;
    links_received(frame, size);
}

/** The limits come from the radio side: the converter cuts above 0.85 V of peak. */
static void measure(int64_t squares, int64_t sum, int count)
{
    static int quiet;
    int mean = sum / count;
    int rms = sqrtf((float)(squares / count - (int64_t)mean * mean)) * scale / 1000;
    middle = mean * scale / 1000;
    millivolts = rms;
    volume_t now = rms < 26 ? VOLUME_NONE : rms < 200 ? VOLUME_LOW : rms <= 600 ? VOLUME_GOOD : VOLUME_HIGH;
    // Speech and packets have short pauses.
    if (now == VOLUME_NONE && ++quiet < 4) return;
    if (now != VOLUME_NONE) quiet = 0;
    volume = now;
}

/** Empties the converter and lowers the sample rate. It must never wait for the modem, or samples get lost. */
static void read_task(void *unused)
{
    static uint8_t raw[BYTES];
    static int16_t memory[TAPS + BLOCK * OVER], out[BLOCK];
    static int taps[TAPS];
    int64_t squares = 0, sum = 0;
    int measured = 0, have = TAPS;

    for (int i = 0; i < TAPS; i++) {
        float x = i - (TAPS - 1) / 2.0f, turn = 2 * (float)M_PI * i / (TAPS - 1);
        // Up to 4400 Hz. A gain of 4 keeps what the average adds below one step.
        taps[i] = lrintf(4 * 32768 * sinf(2 * (float)M_PI * x / 12) / ((float)M_PI * x) * (0.54f - 0.46f * cosf(turn)));
    }
    while (true) {
        uint32_t size = 0;
        if (adc_continuous_read(adc, raw, sizeof raw, &size, portMAX_DELAY) != ESP_OK) continue;
        for (uint32_t i = 0; i < size; i += SOC_ADC_DIGI_RESULT_BYTES) {
            const adc_digi_output_data_t *result = (const void *)&raw[i];
            int value = result->type2.data;
            squares += value * value;
            sum += value;
            measured++;
            memory[have++] = value;
            if (have < TAPS + BLOCK * OVER) continue;
            for (int n = 0; n < BLOCK; n++) {
                int total = 0;
#pragma GCC unroll 8
                for (int j = 0; j < TAPS; j++) total += taps[j] * (memory[n * OVER + j] - 2048);
                out[n] = total >> 15;
            }
            memmove(memory, memory + BLOCK * OVER, TAPS * sizeof *memory);
            have = TAPS;
            samples += BLOCK;
            if (!muted && !testing && xStreamBufferSend(audio, out, sizeof out, 0) != sizeof out) lost++;
        }
        if (measured >= RATE / 4) {
            if (!muted) measure(squares, sum, measured);
            squares = sum = measured = 0;
        }
    }
}

static void modem_task(void *unused)
{
    static int16_t block[BLOCK];
    int64_t worked = 0, since = esp_timer_get_time();
    while (true) {
        size_t size = xStreamBufferReceive(audio, block, sizeof block, pdMS_TO_TICKS(100));
        int64_t start = esp_timer_get_time();
        if (!testing) afsk_rx(&modem, block, size / 2);
        if (sample) {
            links_received(sample, sample_size);
            sample = NULL;
        }
        int64_t now = esp_timer_get_time();
        worked += now - start;
        if (now - since > 1000000) {
            load = worked * 100 / (now - since);
            since = now;
            worked = 0;
        }
    }
}

bool receiver_busy(void) { return afsk_busy(&modem); }
volume_t receiver_volume(void) { return volume; }
void receiver_mute(bool mute) { muted = mute; }

void receiver_sample(const uint8_t *frame, int size)
{
    // The task of the modem does it, because links_received allows one caller only.
    sample_size = size;
    sample = frame;
    while (sample) vTaskDelay(1);
}

void receiver_status(char *text, size_t room)
{
    snprintf(text, room, "volume=%d mV\nmiddle=%d mV\nload=%d %%\nplain=%u\nrepaired=%u\ncorrected=%u\nlost=%u\nsamples=%u\nmemory=%u\nleast memory=%u\nuptime=%d s\n",
             millivolts, middle, load, plain, repaired, corrected, lost, samples, (unsigned)heap_caps_get_free_size(MALLOC_CAP_8BIT),
             (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT), (int)(esp_timer_get_time() / 1000000));
}

typedef struct {
    int right, wrong, size;
    uint8_t frame[100];
} test_t;

static void tested(void *context, const uint8_t *frame, int size, hdlc_how_t how, int fixed)
{
    test_t *test = context;
    if (size == test->size && !memcmp(frame, test->frame, size)) test->right++;
    else test->wrong++;
}

void receiver_test(char *text, size_t room)
{
    static const uint8_t start[] = {'A' << 1, 'P' << 1, 'R' << 1, 'S' << 1, ' ' << 1, ' ' << 1, 0x60, 'N' << 1, '0' << 1, 'C' << 1,
                                    'A' << 1, 'L' << 1, 'L' << 1, 0x61, 3, 0xF0};
    static test_t test;
    static uint8_t bits[600];
    static int16_t sound[BLOCK];
    int64_t spent = 0, longest = 0;
    int total = 0;

    test.right = test.wrong = 0;
    testing = true;
    vTaskDelay(pdMS_TO_TICKS(150)); // the modem finishes its block
    afsk_rx_init(&modem, tested, &test, settings.repair);
    for (int n = 0; n < 20; n++) {
        test.size = sizeof test.frame;
        memcpy(test.frame, start, sizeof start);
        for (int i = sizeof start; i < test.size; i++) test.frame[i] = ' ' + esp_random() % 95;
        hdlc_tx_t tx = {bits, sizeof bits * 8, 0};
        hdlc_flags(&tx, 20);
        hdlc_frame(&tx, test.frame, test.size, n % 2 ? 16 : 0);
        hdlc_flags(&tx, 3);
        afsk_tx_t wave;
        afsk_tx_init(&wave, &tx, AFSK_RATE, 2500);
        int count;
        do {
            count = afsk_tx(&wave, sound, BLOCK);
            for (int i = 0; i < count; i++) sound[i] += (int)(esp_random() % 1601) - 800;
            int64_t before = esp_timer_get_time();
            afsk_rx(&modem, sound, count);
            int64_t took = esp_timer_get_time() - before;
            spent += took;
            if (took > longest) longest = took;
            total += count;
        } while (count == BLOCK);
        vTaskDelay(1);
    }
    snprintf(text, room, "test=%d of 20\nwrong=%d\nload=%d %%\nlongest=%d ms\n", test.right, test.wrong,
             (int)(spent * AFSK_RATE / total / 10000), (int)(longest / 1000));
    afsk_rx_init(&modem, found, NULL, settings.repair);
    testing = false;
}

void receiver_start(void)
{
    adc_unit_t unit;
    adc_channel_t channel;
    ESP_ERROR_CHECK(adc_continuous_io_to_channel(PIN_AUDIO_IN, &unit, &channel));

    adc_cali_handle_t calibration;
    const adc_cali_curve_fitting_config_t curve = {.unit_id = unit, .chan = channel, .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_12};
    int low, high;
    if (adc_cali_create_scheme_curve_fitting(&curve, &calibration) == ESP_OK && adc_cali_raw_to_voltage(calibration, 1000, &low) == ESP_OK &&
        adc_cali_raw_to_voltage(calibration, 3000, &high) == ESP_OK)
        scale = (high - low) / 2;

    const adc_continuous_handle_cfg_t pool = {.max_store_buf_size = BYTES * 6, .conv_frame_size = BYTES};
    ESP_ERROR_CHECK(adc_continuous_new_handle(&pool, &adc));
    adc_digi_pattern_config_t pattern = {.atten = ADC_ATTEN_DB_12, .channel = channel, .unit = unit, .bit_width = 12};
    const adc_continuous_config_t config = {
        .pattern_num = 1,
        .adc_pattern = &pattern,
        .sample_freq_hz = RATE,
        .conv_mode = ADC_CONV_SINGLE_UNIT_1,
    };
    ESP_ERROR_CHECK(adc_continuous_config(adc, &config));

    afsk_rx_init(&modem, found, NULL, settings.repair);
    // To repair a long frame takes a while. The audio waits here, up to 0.6 seconds.
    audio = xStreamBufferCreate(BLOCK * 2 * 60, BLOCK * 2);
    xTaskCreate(modem_task, "modem", 5120, NULL, 5, NULL);
    // The converter goes first: a read before the start fails at once, and the task would never rest.
    ESP_ERROR_CHECK(adc_continuous_start(adc));
    xTaskCreate(read_task, "read", 3072, NULL, 15, NULL);
}
