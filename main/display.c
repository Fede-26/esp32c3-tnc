#include "display.h"
#include <driver/gpio.h>
#include <driver/i2c_master.h>
#include <esp_system.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <string.h>
#include "board.h"
#include "links.h"
#include "receiver.h"
#include "screen.h"
#include "settings.h"
#include "transmitter.h"

#define ADDRESS 0x3C
#define OFFSET 28 // of the visible 72 columns in the 128 of the controller
#define TICK 20   // ms
#define LONG (1500 / TICK)

static i2c_master_dev_handle_t oled;
static view_t view = {.code = -1};
static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;

int display_found(void) { return oled != NULL; }

void display_received(const uint8_t *frame, int size)
{
    view_t next = {0};
    screen_packet(&next, frame, size);
    taskENTER_CRITICAL(&lock);
    memcpy(view.from, next.from, sizeof view.from);
    memcpy(view.text, next.text, sizeof view.text);
    view.received++;
    taskEXIT_CRITICAL(&lock);
}

void display_code(int code) { view.code = code; }

void display_address(const char *address)
{
    taskENTER_CRITICAL(&lock);
    strlcpy(view.address, address, sizeof view.address);
    taskEXIT_CRITICAL(&lock);
}

static bool write(const uint8_t *bytes, int size) { return i2c_master_transmit(oled, bytes, size, 50) == ESP_OK; }

static bool begin(void)
{
    // From U8g2, u8x8_d_ssd1306_72x40.c. The first byte says that commands follow.
    static const uint8_t commands[] = {0x00, 0xAE, 0xD5, 0x80, 0xA8, 0x27, 0xD3, 0x00, 0xAD, 0x30, 0x8D, 0x14, 0x40, 0xA6, 0xA4,
                                       0x20, 0x00, 0xA1, 0xC8, 0xDA, 0x12, 0x81, 0xAF, 0xD9, 0x22, 0xDB, 0x20, 0x2E, 0xAF};
    return write(commands, sizeof commands);
}

static bool show(screen_t screen)
{
    for (int page = 0; page < SCREEN_PAGES; page++) {
        const uint8_t place[] = {0x00, 0x10 | OFFSET >> 4, OFFSET & 15, 0xB0 | page};
        uint8_t line[SCREEN_WIDTH + 1] = {0x40};
        memcpy(line + 1, screen[page], SCREEN_WIDTH);
        if (!write(place, sizeof place) || !write(line, sizeof line)) return false;
    }
    return true;
}

static void task(void *unused)
{
    static screen_t shown, next;
    bool ready = false;
    int held = 0;
    unsigned tick = 0;
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(TICK));
        if (!gpio_get_level(PIN_BUTTON)) {
            if (++held == LONG) {
                settings_set("mode", mode_names[(settings.mode + 1) % 4]);
                transmitter_release();
                esp_restart();
            }
        } else {
            if (held > 1) view.page = (view.page + 1) % PAGES;
            held = 0;
        }
        if (!oled || ++tick % 10) continue;
        if (!ready) {
            ready = begin();
            memset(shown, 0xFF, sizeof shown); // the memory of the display starts with noise
        }
        taskENTER_CRITICAL(&lock);
        view_t now = view;
        taskEXIT_CRITICAL(&lock);
        now.transmitting = transmitter_on();
        now.receiving = receiver_busy();
        now.volume = receiver_volume();
        now.linked = links_connected();
        now.sent = links_sent();
        now.italian = settings.italian;
        screen_draw(next, &now);
        if (!ready || !memcmp(next, shown, sizeof shown)) continue;
        // After an error everything starts again, because the display may have lost its power.
        ready = show(next);
        memcpy(shown, next, sizeof shown);
    }
}

void display_start(void)
{
    gpio_config(&(gpio_config_t){.pin_bit_mask = 1ull << PIN_BUTTON, .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE});
    view.mode = settings.mode;
    strlcpy(view.name, links_name(), sizeof view.name);
    strlcpy(view.password, settings.hotspot, sizeof view.password);

    i2c_master_bus_handle_t bus;
    const i2c_master_bus_config_t config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = PIN_SDA,
        .scl_io_num = PIN_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    const i2c_device_config_t device = {.dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = ADDRESS, .scl_speed_hz = 400000};
    // The TNC also works on a board without a display.
    if (i2c_new_master_bus(&config, &bus) == ESP_OK && i2c_master_probe(bus, ADDRESS, 100) == ESP_OK) i2c_master_bus_add_device(bus, &device, &oled);
    xTaskCreate(task, "display", 3072, NULL, 2, NULL);
}
