#include "screen.h"
#include <stdio.h>
#include <string.h>

extern const uint8_t font[95][5];

static void put(screen_t screen, int line, const char *text)
{
    for (int x = 0; *text && x < SCREEN_COLUMNS; x++, text++) {
        unsigned c = (unsigned char)*text - ' ';
        memcpy(&screen[line][x * 6], font[c < 95 ? c : '?' - ' '], 5);
    }
}

/** Twice as large, on two lines. For six characters at most. */
static void put_large(screen_t screen, int line, const char *text)
{
    for (int at = 0; *text && at < SCREEN_WIDTH; text++, at += 12) {
        unsigned c = (unsigned char)*text - ' ';
        const uint8_t *shape = font[c < 95 ? c : '?' - ' '];
        for (int x = 0; x < 5; x++) {
            unsigned tall = 0;
            for (int bit = 0; bit < 8; bit++)
                if (shape[x] >> bit & 1) tall |= 3 << bit * 2;
            for (int i = 0; i < 2; i++) {
                screen[line][at + x * 2 + i] = tall;
                screen[line + 1][at + x * 2 + i] = tall >> 8;
            }
        }
    }
}

static void invert(screen_t screen, int line)
{
    for (int x = 0; x < SCREEN_WIDTH; x++) screen[line][x] ^= 0x7F; // the last row keeps a distance to the next line
}

static void state(screen_t screen, const view_t *v)
{
    static const char *const modes[] = {"USB", "BLE", "HOTSPOT", "WI-FI"};
    static const char *const volumes[2][4] = {{"NO AUDIO", "VOL LOW", "VOL GOOD", "VOL HIGH"}, {"NO AUDIO", "VOL BASSO", "VOL GIUSTO", "VOL ALTO"}};
    char line[24];
    snprintf(line, sizeof line, "%-8s%4s", modes[v->mode], v->transmitting ? "TX" : v->receiving ? "RX" : v->linked ? "ON" : "--");
    put(screen, 0, line);
    invert(screen, 0);
    put(screen, 1, volumes[v->italian][v->volume]);
    // A blinking text would be missed. The wrong levels stand out by their colour.
    if (v->volume == 1 || v->volume == 3) invert(screen, 1);
    snprintf(line, sizeof line, "RX %u", v->received);
    put(screen, 2, line);
    snprintf(line, sizeof line, "TX %u", v->sent);
    put(screen, 3, line);
    put(screen, 4, v->from[0] ? v->from : v->name);
}

static void packet(screen_t screen, const view_t *v)
{
    if (!v->from[0]) {
        put(screen, 1, v->italian ? "Nessun" : "No packet");
        put(screen, 2, v->italian ? "pacchetto" : "yet");
        return;
    }
    put(screen, 0, v->from);
    invert(screen, 0);
    for (int i = 0; i < 4 && (int)strlen(v->text) > i * SCREEN_COLUMNS; i++) put(screen, i + 1, v->text + i * SCREEN_COLUMNS);
}

static void link(screen_t screen, const view_t *v)
{
    put(screen, 0, v->name);
    invert(screen, 0);
    if (v->mode == 2) {
        put(screen, 1, "Password:");
        put(screen, 2, v->password);
    }
    if (v->mode >= 2) {
        // An address can be longer than one line.
        put(screen, 3, v->address[0] ? v->address : v->italian ? "In attesa" : "Waiting");
        if (strlen(v->address) > SCREEN_COLUMNS) put(screen, 4, v->address + SCREEN_COLUMNS);
    } else {
        put(screen, 2, v->linked ? (v->italian ? "Collegato" : "Connected") : v->italian ? "In attesa" : "Waiting");
    }
}

static void menu(screen_t screen, const view_t *v)
{
    char line[32];
    snprintf(line, sizeof line, "MENU %5d/%d", v->place, v->places);
    put(screen, 0, line);
    invert(screen, 0);
    put(screen, 1, v->item);
    put(screen, 2, v->value);
    put(screen, 4, v->place > v->places - 2 ? (v->italian ? "tieni: ok" : "hold: ok") : v->italian ? "tieni:cambia" : "hold: change");
}

void screen_draw(screen_t screen, const view_t *v)
{
    memset(screen, 0, sizeof(screen_t));
    if (v->code >= 0) {
        char code[12];
        snprintf(code, sizeof code, "%06d", v->code);
        put(screen, 0, v->italian ? "CODICE" : "CODE");
        put_large(screen, 2, code);
        return;
    }
    if (v->place) menu(screen, v);
    else if (v->page == PAGE_PACKET) packet(screen, v);
    else if (v->page == PAGE_LINK) link(screen, v);
    else state(screen, v);
}

void screen_packet(view_t *v, const uint8_t *frame, int size)
{
    if (size < 16) return;
    int at = 0;
    for (int i = 7; i < 13; i++)
        if (frame[i] >> 1 != ' ') v->from[at++] = frame[i] >> 1;
    int station = frame[13] >> 1 & 15;
    if (station) at += snprintf(v->from + at, sizeof v->from - at, "-%d", station);
    v->from[at] = 0;

    int start = 14;
    while (start < size && !(frame[start - 1] & 1)) start += 7;
    start += 2;
    const uint8_t *info = frame + start;
    int left = size - start;
    at = 0;
    // A message: ":ADDRESSEE:text{12". Its number is of no use here.
    if (left > 11 && info[0] == ':' && info[10] == ':') {
        v->text[at++] = '>';
        for (int i = 1; i < 10 && info[i] != ' '; i++) v->text[at++] = info[i];
        v->text[at++] = ' ';
        info += 11;
        left -= 11;
        for (int i = 0; i < left; i++)
            if (info[i] == '{') left = i;
    }
    for (int i = 0; i < left && at < (int)sizeof v->text - 1; i++) v->text[at++] = info[i] >= ' ' && info[i] < 127 ? info[i] : '.';
    v->text[at] = 0;
}
