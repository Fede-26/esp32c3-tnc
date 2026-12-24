#pragma once
/* The OLED and the button. */
#include <stdint.h>

void display_start(void);
/** Shows the last packet from the radio. */
void display_received(const uint8_t *frame, int size);
/** Shows the code to pair, or hides it with -1. */
void display_code(int code);
void display_address(const char *address);
/** One line: whether the display answers. */
int display_found(void);
