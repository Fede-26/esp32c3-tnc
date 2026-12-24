// Takes frames apart for the display. Frames from the air can hold anything.
#include "screen.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
static view_t view;

static void check(const char *name, const char *from, const char *text)
{
    bool ok = !strcmp(view.from, from) && !strcmp(view.text, text);
    printf("%s %s: %s | %s\n", ok ? "ok  " : "FAIL", name, view.from, view.text);
    failures += !ok;
}

static int make(uint8_t *frame, const char *sender, int station, int repeaters, const char *text)
{
    int n = 0;
    for (int i = 0; i < 2 + repeaters; i++) {
        for (int j = 0; j < 6; j++) frame[n++] = (i == 1 ? sender : "APRS  ")[j] << 1;
        frame[n++] = 0x60 | (i == 1 ? station : 0) << 1 | (i == 1 + repeaters);
    }
    frame[n++] = 0x03;
    frame[n++] = 0xF0;
    memcpy(frame + n, text, strlen(text));
    return n + strlen(text);
}

int main(void)
{
    uint8_t frame[400];
    screen_packet(&view, frame, make(frame, "N0CALL", 15, 8, ">Hello"));
    check("status with eight repeaters", "N0CALL-15", ">Hello");
    screen_packet(&view, frame, make(frame, "N0CA  ", 0, 0, ":N0CALL-9 :Hi there{12"));
    check("message", "N0CA", ">N0CALL-9 Hi there");
    screen_packet(&view, frame, make(frame, "N0CALL", 0, 0, ">\xC3\xA8\n~"));
    check("other characters", "N0CALL", ">...~");
    screen_packet(&view, frame, make(frame, "N0CALL", 0, 0, ""));
    check("empty", "N0CALL", "");

    srand(1);
    for (int i = 0; i < 100000; i++) {
        // Of the exact size, so that a read past the end stops the test.
        int size = rand() % 60;
        uint8_t *random = malloc(size ? size : 1);
        for (int j = 0; j < size; j++) random[j] = rand();
        view = (view_t){.code = -1, .page = i % PAGES, .mode = i % 4, .volume = rand() % 4, .italian = rand() % 2, .received = rand(), .sent = rand()};
        screen_packet(&view, random, size);
        screen_t screen;
        screen_draw(screen, &view);
        free(random);
    }
    puts("ok   100000 random frames");
    return failures != 0;
}
