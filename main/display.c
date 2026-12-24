#include "display.h"
#include <driver/gpio.h>
#include <driver/i2c_master.h>
#include <esp_system.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <string.h>
#include "board.h"
#include "links.h"
#include "menu.h"
#include "receiver.h"
#include "screen.h"
#include "settings.h"
#include "transmitter.h"

#define ADDRESS 0x3C
#define OFFSET 28 // of the visible 72 columns in the 128 of the controller
#define TICK 20   // ms
#define LONG (800 / TICK)
#define AGAIN (600 / TICK) // while the button stays down
#define FORGOTTEN (30000 / TICK)

static i2c_master_bus_handle_t bus;
static i2c_master_dev_handle_t oled;
static view_t view = {.code = -1};
static menu_t menu;
static bool open;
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

static bool begin(bool rotated)
{
    // From U8g2, u8x8_d_ssd1306_72x40.c. The first byte says that commands follow.
    static const uint8_t commands[] = {0x00, 0xAE, 0xD5, 0x80, 0xA8, 0x27, 0xD3, 0x00, 0xAD, 0x30, 0x8D, 0x14, 0x40, 0xA6, 0xA4,
                                       0x20, 0x00, 0xDA, 0x12, 0x81, 0xAF, 0xD9, 0x22, 0xDB, 0x20, 0x2E, 0xAF};
    // The visible columns are in the middle of the controller, so OFFSET is the same both ways.
    const uint8_t direction[] = {0x00, rotated ? 0xA0 : 0xA1, rotated ? 0xC0 : 0xC8};
    return write(direction, sizeof direction) && write(commands, sizeof commands);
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

// The TNC also works on a board without a display.
static void find(void)
{
    const i2c_device_config_t device = {.dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = ADDRESS, .scl_speed_hz = 400000};
    if (!bus) return;
    if (i2c_master_probe(bus, ADDRESS, 100) == ESP_OK) i2c_master_bus_add_device(bus, &device, &oled);
    // A restart can cut a transfer in half. The display then holds the data line until it gets the missing clocks.
    else i2c_master_bus_reset(bus);
}

static bool pressed(void) { return !gpio_get_level(PIN_BUTTON); }

static void save(void)
{
    menu_save(&menu, settings_set);
    if (!menu_restarts(&menu)) return;
    // The chip must not find the button pressed when it starts, or it could wait for a new firmware.
    while (pressed()) vTaskDelay(pdMS_TO_TICKS(TICK));
    transmitter_release();
    esp_restart();
}

/** True if a button that stays down may go on. */
static bool hold(void)
{
    if (!open) {
        menu_open(&menu, &settings);
        open = true;
        // Without a display nobody sees a menu. There the button goes to the next mode.
        if (!oled) {
            menu_hold(&menu);
            save();
        }
        return false;
    }
    menu_end_t end = menu_hold(&menu);
    if (end == MENU_STAY) return true;
    open = false;
    if (end == MENU_SAVE) save();
    return false;
}

static void button(void)
{
    static int held, idle;
    static bool again;
    if (pressed()) {
        idle = 0;
        held++;
        if (held == LONG || (again && held > LONG && (held - LONG) % AGAIN == 0)) again = hold();
        return;
    }
    if (held > 1 && held < LONG) {
        if (open) menu_next(&menu);
        else view.page = (view.page + 1) % PAGES;
    }
    held = 0;
    again = false;
    if (++idle > FORGOTTEN) open = false;
}

static void task(void *unused)
{
    static screen_t shown, next;
    bool ready = false, rotated = false;
    unsigned tick = 0;
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(TICK));
        button();
        if (++tick % 10) continue;
        // When the power comes on, the display can be slower than the chip.
        if (!oled && tick % 50 == 0) find();
        if (!oled) continue;
        // At once from the menu too, to see it before it is saved.
        bool wanted = open ? menu.draft.rotated : settings.rotated;
        if (!ready || wanted != rotated) {
            rotated = wanted;
            ready = begin(rotated);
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
        now.italian = open ? menu.draft.italian : settings.italian;
        if (open) {
            now.place = menu.place + 1;
            now.places = menu_places();
            menu_text(&menu, now.item, now.value);
        }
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

    const i2c_master_bus_config_t config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = PIN_SDA,
        .scl_io_num = PIN_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    if (i2c_new_master_bus(&config, &bus) == ESP_OK) find();
    xTaskCreate(task, "display", 3072, NULL, 2, NULL);
}
