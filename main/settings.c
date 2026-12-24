#include "settings.h"
#include <esp_random.h>
#include <nvs.h>
#include <nvs_flash.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *const mode_names[4] = {"usb", "ble", "hotspot", "network"};
settings_t settings;

static const struct {
    const char *name;
    int *value;
    int standard, least, most;
} numbers[] = {
    {"mode", &settings.mode, MODE_BLE, 0, 3},
    {"delay", &settings.delay, 50, 0, 255},
    {"persistence", &settings.persistence, 63, 0, 255},
    {"slot", &settings.slot, 10, 1, 255},
    {"fx25", &settings.fx25, 0, 0, 64},
    {"level", &settings.level, 90, 1, 100},
    {"repair", &settings.repair, 1, 0, 1},
    {"pairing", &settings.pairing, 1, 0, 1},
    {"italian", &settings.italian, 0, 0, 1},
    {"rotated", &settings.rotated, 0, 0, 1},
};
#define NUMBERS (int)(sizeof numbers / sizeof *numbers)

static const struct {
    const char *name;
    char *value;
    size_t room;
} texts[] = {
    {"ssid", settings.ssid, sizeof settings.ssid},
    {"password", settings.password, sizeof settings.password},
};
#define TEXTS (int)(sizeof texts / sizeof *texts)

static nvs_handle_t store;

void settings_load(void)
{
    esp_err_t error = nvs_flash_init();
    if (error == ESP_ERR_NVS_NO_FREE_PAGES || error == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        error = nvs_flash_init();
    }
    ESP_ERROR_CHECK(error);
    ESP_ERROR_CHECK(nvs_open("tnc", NVS_READWRITE, &store));
    for (int i = 0; i < NUMBERS; i++) {
        int32_t value;
        *numbers[i].value = nvs_get_i32(store, numbers[i].name, &value) == ESP_OK ? value : numbers[i].standard;
    }
    for (int i = 0; i < TEXTS; i++) {
        size_t room = texts[i].room;
        if (nvs_get_str(store, texts[i].name, texts[i].value, &room) != ESP_OK) texts[i].value[0] = 0;
    }
    size_t room = sizeof settings.hotspot;
    if (nvs_get_str(store, "hotspot", settings.hotspot, &room) != ESP_OK) {
        // Digits are easy to type from a small display.
        for (int i = 0; i < 10; i++) settings.hotspot[i] = '0' + esp_random() % 10;
        settings.hotspot[10] = 0;
        nvs_set_str(store, "hotspot", settings.hotspot);
        nvs_commit(store);
    }
}

bool settings_set(const char *name, const char *value)
{
    for (int i = 0; i < TEXTS; i++) {
        if (strcmp(name, texts[i].name)) continue;
        size_t size = strlen(value);
        // WPA2 needs from 8 characters. None means an open network.
        if (size >= texts[i].room || (texts[i].value == settings.password && size && size < 8)) return false;
        strcpy(texts[i].value, value);
        return nvs_set_str(store, name, value) == ESP_OK && nvs_commit(store) == ESP_OK;
    }
    for (int i = 0; i < NUMBERS; i++) {
        if (strcmp(name, numbers[i].name)) continue;
        char *end;
        long number = strtol(value, &end, 10);
        if (numbers[i].value == &settings.mode)
            for (int m = 0; m < 4; m++)
                if (!strcmp(value, mode_names[m])) number = m, end = "";
        if (!*value || *end || number < numbers[i].least || number > numbers[i].most) return false;
        if (numbers[i].value == &settings.fx25 && number != 0 && number != 16 && number != 32 && number != 64) return false;
        *numbers[i].value = number;
        return nvs_set_i32(store, name, number) == ESP_OK && nvs_commit(store) == ESP_OK;
    }
    return false;
}

void settings_list(char *text, size_t room)
{
    size_t at = snprintf(text, room, "mode=%s\n", mode_names[settings.mode]);
    for (int i = 1; i < NUMBERS && at < room; i++) at += snprintf(text + at, room - at, "%s=%d\n", numbers[i].name, *numbers[i].value);
    if (at < room) snprintf(text + at, room - at, "ssid=%s\n", settings.ssid);
}
