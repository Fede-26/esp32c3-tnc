#pragma once
/* The settings that one button can change. Nothing takes effect before the user chooses to save. */
#include "settings.h"

#define MENU_ROOM 13

typedef enum { MENU_STAY, MENU_SAVE, MENU_CANCEL } menu_end_t;

typedef struct {
    int place;
    settings_t before, draft;
} menu_t;

void menu_open(menu_t *menu, const settings_t *settings);
/** A short press: the next line. */
void menu_next(menu_t *menu);
/** A long press: the next value, or the end. */
menu_end_t menu_hold(menu_t *menu);
/** Whether the changes work only after a restart. */
bool menu_restarts(const menu_t *menu);
/** Passes what changed to a function such as settings_set. */
void menu_save(const menu_t *menu, bool (*set)(const char *name, const char *value));

int menu_places(void);
/** What the display shows: at most 12 characters each. */
void menu_text(const menu_t *menu, char name[MENU_ROOM], char value[MENU_ROOM]);
