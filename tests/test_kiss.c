#include "kiss.h"
#include <stdio.h>
#include <string.h>

static int failures;
static void check(const char *name, bool ok)
{
    printf("%s %s\n", ok ? "ok  " : "FAIL", name);
    failures += !ok;
}

static kiss_rx_t rx;
static int feed(const uint8_t *bytes, int size)
{
    int commands = 0;
    for (int i = 0; i < size; i++) commands += kiss_rx(&rx, bytes[i]);
    return commands;
}

int main(void)
{
    uint8_t frame[HDLC_MOST], out[KISS_ROOM(HDLC_MOST)];
    for (int i = 0; i < HDLC_MOST; i++) frame[i] = i;
    int size = kiss_encode(out, KISS_DATA, frame, HDLC_MOST);
    check("a full frame with every byte", feed(out, size) == 1 && rx.size == HDLC_MOST + 1 && !memcmp(rx.data + 1, frame, HDLC_MOST));
    check("again, after the first one", feed(out, size) == 1 && rx.size == HDLC_MOST + 1 && !memcmp(rx.data + 1, frame, HDLC_MOST));
    check("one separator between two", feed((uint8_t[]){0, 1, 0xC0, 0, 2, 0xC0}, 6) == 2 && rx.data[1] == 2);
    check("nothing between separators", feed((uint8_t[]){0xC0, 0xC0, 0xC0}, 3) == 0);
    memset(&rx, 0, sizeof rx);
    check("bytes before the first separator", feed((uint8_t[]){7, 7, 0xC0, 1, 30, 0xC0}, 6) == 1 && rx.size == 2 && rx.data[1] == 30);
    uint8_t large[600] = {0xC0};
    large[599] = 0xC0;
    check("too long", feed(large, 600) == 0);
    check("a wrong escape", feed((uint8_t[]){0, 0xDB, 5, 0xC0}, 4) == 0);
    check("fine after both", feed((uint8_t[]){2, 63, 0xC0}, 3) == 1 && rx.data[0] == KISS_PERSISTENCE);
    return failures != 0;
}
