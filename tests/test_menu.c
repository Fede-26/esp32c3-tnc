// Walks through the menu with one button.
#include "menu.h"
#include <stdio.h>
#include <string.h>

static int failures;
static char saved[200];

static void check(const char *name, bool ok)
{
    printf("%s %s\n", ok ? "ok  " : "FAIL", name);
    failures += !ok;
}

static bool set(const char *name, const char *value)
{
    snprintf(saved + strlen(saved), sizeof saved - strlen(saved), "%s=%s ", name, value);
    return true;
}

static void go(menu_t *menu, int place)
{
    while (menu->place != place) menu_next(menu);
}

static bool shows(const menu_t *menu, const char *name, const char *value)
{
    char a[MENU_ROOM], b[MENU_ROOM];
    menu_text(menu, a, b);
    return !strcmp(a, name) && !strcmp(b, value);
}

int main(void)
{
    const settings_t start = {.mode = MODE_BLE, .delay = 50, .level = 85, .repair = 1, .pairing = 1};
    int last = menu_places();
    menu_t menu;

    menu_open(&menu, &start);
    check("starts with the connection", shows(&menu, "Connection", "BLE"));
    go(&menu, last - 2);
    check("nothing to restart for", shows(&menu, "Save", "") && menu_hold(&menu) == MENU_SAVE);
    menu_save(&menu, set);
    check("saves nothing without a change", !saved[0]);
    menu_next(&menu);
    check("cancel", shows(&menu, "Cancel", "") && menu_hold(&menu) == MENU_CANCEL);
    menu_next(&menu);
    check("goes around", menu.place == 0);

    menu_hold(&menu);
    check("hotspot", shows(&menu, "Connection", "HOTSPOT"));
    menu_hold(&menu);
    check("no network without a name", shows(&menu, "Connection", "USB"));
    strcpy(menu.draft.ssid, "Home");
    menu_hold(&menu), menu_hold(&menu), menu_hold(&menu);
    check("network with a name", shows(&menu, "Connection", "WI-FI"));
    menu_next(&menu);
    menu_hold(&menu);
    check("a level between the steps", shows(&menu, "TX level", "90 %"));
    menu_hold(&menu), menu_hold(&menu);
    check("the level starts again", shows(&menu, "TX level", "10 %"));
    go(&menu, 3);
    menu_hold(&menu);
    check("check bytes", shows(&menu, "TX FX.25", "16 bytes"));
    go(&menu, 6);
    menu_hold(&menu);
    check("the language changes at once", shows(&menu, "Lingua", "Italiano"));
    menu_next(&menu);
    menu_hold(&menu);
    check("rotation", shows(&menu, "Ruota 180", "ON"));
    go(&menu, last - 2);
    check("says that it restarts", shows(&menu, "Salva", "e riavvia") && menu_restarts(&menu));
    menu_save(&menu, set);
    check("saves only the changes", !strcmp(saved, "mode=3 level=10 fx25=16 italian=1 rotated=1 "));

    menu_open(&menu, &start);
    go(&menu, 1);
    menu_hold(&menu);
    check("a new level needs no restart", !menu_restarts(&menu));
    menu_open(&menu, &start);
    check("open again forgets", !memcmp(&menu.draft, &start, sizeof start));

    // Every value of every line fits on the display: snprintf and strcpy would stop the test.
    for (int language = 0; language < 2; language++) {
        settings_t all = start;
        all.italian = language;
        menu_open(&menu, &all);
        for (int i = 0; i < last; i++, menu_next(&menu)) {
            char a[MENU_ROOM], b[MENU_ROOM];
            for (int j = 0; j < 12; j++) {
                menu_text(&menu, a, b);
                menu_hold(&menu);
            }
            if (i == 6 && menu.draft.italian != language) menu_hold(&menu);
        }
    }
    puts("ok   all lines fit");
    return failures != 0;
}
