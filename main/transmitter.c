#include "transmitter.h"
#include <afsk.h>
#include <driver/gpio.h>
#include <driver/i2s_pdm.h>
#include <esp_random.h>
#include <freertos/FreeRTOS.h>
#include <freertos/message_buffer.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <string.h>
#include "board.h"
#include "receiver.h"
#include "settings.h"

#define RATE 48000
#define BLOCK 480 // 10 ms
/** Room for the longest delay and the longest frame, also with FX.25. */
#define FLAGS (255 * 10 * 1200 / 8000)
#define BYTES (FLAGS + HDLC_TONES / 8 + FX25_BLOCK + 40)
#define TAIL 3

volatile int kiss_delay, kiss_persistence, kiss_slot, kiss_duplex;
static MessageBufferHandle_t queue;
static SemaphoreHandle_t writing;
static i2s_chan_handle_t sound;
static volatile bool on;

void transmitter_release(void)
{
    gpio_set_level(PIN_PTT, 0);
    gpio_config(&(gpio_config_t){.pin_bit_mask = 1ull << PIN_PTT, .mode = GPIO_MODE_OUTPUT});
    gpio_set_level(PIN_PTT, 0);
}

bool transmitter_on(void) { return on; }

bool transmitter_send(const uint8_t *frame, int size)
{
    if (size < HDLC_LEAST || size > HDLC_MOST) return false;
    // The buffer allows one writer at a time, and each connection has its own task.
    xSemaphoreTake(writing, portMAX_DELAY);
    bool sent = xMessageBufferSend(queue, frame, size, 0) == size;
    xSemaphoreGive(writing);
    return sent;
}

/** Waits until the channel is free, then for as many slots as the dice say, so that two stations do not start together. */
static void wait_for_channel(void)
{
    if (kiss_duplex) return;
    while (true) {
        while (receiver_busy()) vTaskDelay(pdMS_TO_TICKS(10));
        if ((int)(esp_random() & 255) <= kiss_persistence) return;
        vTaskDelay(pdMS_TO_TICKS(kiss_slot * 10));
    }
}

static void task(void *unused)
{
    static uint8_t frame[HDLC_MOST], bytes[BYTES];
    static int16_t block[BLOCK];
    while (true) {
        int size = xMessageBufferReceive(queue, frame, sizeof frame, portMAX_DELAY);
        hdlc_tx_t bits = {bytes, sizeof bytes * 8, 0};
        hdlc_flags(&bits, kiss_delay * 10 * 1200 / 8000 + 1);
        hdlc_frame(&bits, frame, size, settings.fx25);
        hdlc_flags(&bits, TAIL);
        if (bits.size > bits.room) continue;
        wait_for_channel();

        afsk_tx_t wave;
        afsk_tx_init(&wave, &bits, RATE, 32767 * settings.level / 100);
        receiver_mute(true);
        // Fills the memory of the sound output first, so that it starts with the PTT.
        int count = afsk_tx(&wave, block, BLOCK);
        size_t loaded = 0;
        i2s_channel_preload_data(sound, block, count * 2, &loaded);
        on = true;
        gpio_set_level(PIN_PTT, 1);
        bool fine = i2s_channel_enable(sound) == ESP_OK;
        size_t at = loaded / 2;
        while (fine && count) {
            size_t written;
            fine = i2s_channel_write(sound, block + at, (count - at) * 2, &written, 200) == ESP_OK;
            at = 0;
            count = afsk_tx(&wave, block, BLOCK);
        }
        // Silence pushes the last tones out of the memory.
        memset(block, 0, sizeof block);
        for (int i = 0; fine && i < 5; i++) {
            size_t written;
            fine = i2s_channel_write(sound, block, sizeof block, &written, 200) == ESP_OK;
        }
        gpio_set_level(PIN_PTT, 0);
        i2s_channel_disable(sound);
        on = false;
        vTaskDelay(pdMS_TO_TICKS(50)); // the radio goes back to listening
        receiver_mute(false);
    }
}

void transmitter_start(void)
{
    kiss_delay = settings.delay;
    kiss_persistence = settings.persistence;
    kiss_slot = settings.slot;
    queue = xMessageBufferCreate(4096);
    writing = xSemaphoreCreateMutex();

    i2s_chan_config_t channel = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    channel.dma_desc_num = 4;
    channel.dma_frame_num = BLOCK;
    channel.auto_clear = true;
    ESP_ERROR_CHECK(i2s_new_channel(&channel, &sound, NULL));
    i2s_pdm_tx_config_t config = {
        .clk_cfg = I2S_PDM_TX_CLK_DAC_DEFAULT_CONFIG(RATE),
        .slot_cfg = I2S_PDM_TX_SLOT_DAC_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
        .gpio_cfg = {.clk = GPIO_NUM_NC, .dout = PIN_AUDIO_OUT, .dout2 = GPIO_NUM_NC},
    };
    ESP_ERROR_CHECK(i2s_channel_init_pdm_tx_mode(sound, &config));
    xTaskCreate(task, "transmit", 4096, NULL, 10, NULL);
}
