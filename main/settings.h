#pragma once
/* What survives a restart. The page of the Wi-Fi mode and the KISS command 6 change it by name. */
#include <stdbool.h>
#include <stddef.h>

typedef enum { MODE_USB, MODE_BLE, MODE_HOTSPOT, MODE_NETWORK } radio_mode_t;
extern const char *const mode_names[4];

typedef struct {
    int mode;        // radio_mode_t
    int delay;       // of the KISS command 1: 10 ms each
    int persistence; // of the KISS command 2
    int slot;        // of the KISS command 3: 10 ms each
    int fx25;        // check bytes: 0, 16, 32 or 64
    int level;       // of the transmitted audio, as a percentage
    int repair;      // 1 to look for wrong bits
    int pairing;     // 1 to ask for the code on the display before BLE works
    int italian;     // language of the display
    int rotated;     // 1 to turn the display by 180 degrees
    char ssid[33], password[65];
    char hotspot[17]; // the password of the hotspot, made at the first start
} settings_t;

extern settings_t settings;

void settings_load(void);
/** Takes one value and saves it. False if there is no such name or the value is not valid. */
bool settings_set(const char *name, const char *value);
/** Writes "name=value" lines, without the passwords. */
void settings_list(char *text, size_t room);
