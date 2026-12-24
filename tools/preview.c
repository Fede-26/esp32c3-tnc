// Draws the pages of the display as one PBM picture: cc -I../main preview.c ../main/screen.c ../main/font.c && ./a.out > pages.pbm
#include "screen.h"
#include <stdio.h>
#include <string.h>

#define SCALE 4
#define GAP 6

int main(void)
{
    const char *message = "\x82\xA0\xA4\xA6\x40\x40\x60\x9C\x60\x86\x82\x98\x98\x6F\x03\xF0:N0CALL-9 :See you at the hut at noon{12";
    view_t base = {.code = -1, .mode = 1, .volume = 2, .linked = true, .name = "TNC-1A2B", .received = 12, .sent = 3, .password = "0123456789"};
    screen_packet(&base, (const uint8_t *)message, 16 + strlen(message + 16));
    view_t views[8];
    for (int i = 0; i < 8; i++) views[i] = base;
    views[0].from[0] = 0;
    views[1].volume = 3;
    views[2].transmitting = true;
    views[3].page = PAGE_PACKET;
    views[4].code = 48213;
    views[5].page = PAGE_LINK, views[5].mode = 2, strcpy(views[5].address, "192.168.4.1");
    views[6].page = PAGE_LINK, views[6].mode = 3, strcpy(views[6].address, "192.168.100.123");
    views[7].place = 1, views[7].places = 10, strcpy(views[7].item, "Connection"), strcpy(views[7].value, "BLE");

    int width = 4 * (SCREEN_WIDTH + GAP) + GAP, height = 2 * (SCREEN_PAGES * 8 + GAP) + GAP;
    static screen_t screens[8];
    for (int i = 0; i < 8; i++) screen_draw(screens[i], &views[i]);
    printf("P1 %d %d\n", width * SCALE, height * SCALE);
    for (int y = 0; y < height * SCALE; y++) {
        for (int x = 0; x < width * SCALE; x++) {
            int px = x / SCALE - GAP, py = y / SCALE - GAP, cx = px / (SCREEN_WIDTH + GAP), cy = py / (SCREEN_PAGES * 8 + GAP);
            int ix = px % (SCREEN_WIDTH + GAP), iy = py % (SCREEN_PAGES * 8 + GAP);
            bool inside = px >= 0 && py >= 0 && ix < SCREEN_WIDTH && iy < SCREEN_PAGES * 8 && cx < 4 && cy < 2;
            // The lit points are white, the space between the pages too.
            putchar(inside && !(screens[cy * 4 + cx][iy / 8][ix] >> iy % 8 & 1) ? '1' : '0');
        }
        putchar('\n');
    }
}
