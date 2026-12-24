#include "menu.h"
#include <stdio.h>
#include <string.h>

typedef enum { ON_OFF, MODE, PERCENT, DELAY, CHECK, LANGUAGE } kind_t;

static const struct {
    const char *setting, *name[2];
    size_t at; // in settings_t
    kind_t kind;
    bool restart;
} items[] = {
    {"mode", {"Connection", "Collegamento"}, offsetof(settings_t, mode), MODE, true},
    {"level", {"TX level", "Livello TX"}, offsetof(settings_t, level), PERCENT, false},
    {"delay", {"TX delay", "Ritardo TX"}, offsetof(settings_t, delay), DELAY, true},
    {"fx25", {"TX FX.25", "FX.25 in TX"}, offsetof(settings_t, fx25), CHECK, false},
    {"repair", {"Repair", "Riparazione"}, offsetof(settings_t, repair), ON_OFF, true},
    {"pairing", {"Pairing code", "Codice BLE"}, offsetof(settings_t, pairing), ON_OFF, true},
    {"italian", {"Language", "Lingua"}, offsetof(settings_t, italian), LANGUAGE, false},
    {"rotated", {"Rotate 180", "Ruota 180"}, offsetof(settings_t, rotated), ON_OFF, false},
};
#define ITEMS (int)(sizeof items / sizeof *items)
// After the settings: save, cancel.

#define VALUE(settings, i) (*(int *)((char *)(settings) + items[i].at))

static const struct {
    int least, most, step;
} ranges[] = {[PERCENT] = {10, 100, 10}, [DELAY] = {10, 100, 10}};

int menu_places(void) { return ITEMS + 2; }

void menu_open(menu_t *menu, const settings_t *settings)
{
    menu->place = 0;
    menu->before = menu->draft = *settings;
}

void menu_next(menu_t *menu) { menu->place = (menu->place + 1) % menu_places(); }

static int following(const menu_t *menu, int i)
{
    int value = VALUE(&menu->draft, i);
    switch (items[i].kind) {
    case MODE:
        value = (value + 1) % 4;
        // Without a name there is no network to join. The page of the hotspot or a computer sets it.
        return value == MODE_NETWORK && !menu->draft.ssid[0] ? MODE_USB : value;
    case CHECK:
        return value == 0 ? 16 : value == 16 ? 32 : value == 32 ? 64 : 0;
    case PERCENT:
    case DELAY: {
        // A computer can set values between the steps.
        int step = ranges[items[i].kind].step, next = (value / step + 1) * step;
        return next > ranges[items[i].kind].most ? ranges[items[i].kind].least : next;
    }
    default:
        return !value;
    }
}

menu_end_t menu_hold(menu_t *menu)
{
    if (menu->place == ITEMS) return MENU_SAVE;
    if (menu->place > ITEMS) return MENU_CANCEL;
    VALUE(&menu->draft, menu->place) = following(menu, menu->place);
    return MENU_STAY;
}

bool menu_restarts(const menu_t *menu)
{
    for (int i = 0; i < ITEMS; i++)
        if (items[i].restart && VALUE(&menu->draft, i) != VALUE(&menu->before, i)) return true;
    return false;
}

void menu_save(const menu_t *menu, bool (*set)(const char *name, const char *value))
{
    for (int i = 0; i < ITEMS; i++) {
        if (VALUE(&menu->draft, i) == VALUE(&menu->before, i)) continue;
        char value[12];
        snprintf(value, sizeof value, "%d", VALUE(&menu->draft, i));
        set(items[i].setting, value);
    }
}

void menu_text(const menu_t *menu, char name[MENU_ROOM], char value[MENU_ROOM])
{
    static const char *const modes[] = {"USB", "BLE", "HOTSPOT", "WI-FI"};
    int i = menu->place, italian = menu->draft.italian;
    if (i >= ITEMS) {
        strcpy(name, i == ITEMS ? (italian ? "Salva" : "Save") : italian ? "Annulla" : "Cancel");
        strcpy(value, i == ITEMS && menu_restarts(menu) ? (italian ? "e riavvia" : "and restart") : "");
        return;
    }
    strcpy(name, items[i].name[italian]);
    int number = VALUE(&menu->draft, i);
    switch (items[i].kind) {
    case MODE:
        strcpy(value, modes[number]);
        break;
    case PERCENT:
        snprintf(value, MENU_ROOM, "%d %%", number);
        break;
    case DELAY:
        snprintf(value, MENU_ROOM, "%d ms", number * 10);
        break;
    case CHECK:
        if (number) snprintf(value, MENU_ROOM, "%d bytes", number);
        else strcpy(value, "OFF");
        break;
    case LANGUAGE:
        strcpy(value, number ? "Italiano" : "English");
        break;
    default:
        strcpy(value, number ? "ON" : "OFF");
    }
}
