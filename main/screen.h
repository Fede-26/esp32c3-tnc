#pragma once
/* What the display shows, apart from how it gets there: tools/preview.c draws the same pictures on a computer. */
#include <stdbool.h>
#include <stdint.h>

#define SCREEN_WIDTH 72
#define SCREEN_PAGES 5 // of 8 lines each
#define SCREEN_COLUMNS 12

typedef enum { PAGE_STATE, PAGE_PACKET, PAGE_LINK, PAGES } page_t;

typedef struct {
    page_t page;
    bool italian, transmitting, receiving, linked;
    int volume;             // volume_t
    int mode;               // radio_mode_t
    int code;               // to pair, or -1
    unsigned received, sent;
    char name[13];          // of this device
    char from[10], text[68]; // of the last packet
    char address[16];       // on the network
    char password[17];      // of the hotspot
    int place, places;      // in the menu, from 1. 0 while it is closed
    char item[13], value[13];
} view_t;

typedef uint8_t screen_t[SCREEN_PAGES][SCREEN_WIDTH];

void screen_draw(screen_t screen, const view_t *view);
/** Takes the sender and the text out of a frame. */
void screen_packet(view_t *view, const uint8_t *frame, int size);
