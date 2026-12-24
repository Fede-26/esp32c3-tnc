#pragma once
/* The audio of the radio: samples, volume and packets. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum { VOLUME_NONE, VOLUME_LOW, VOLUME_GOOD, VOLUME_HIGH } volume_t;

void receiver_start(void);
/** Whether someone is sending data. */
bool receiver_busy(void);
volume_t receiver_volume(void);
/** Drops the audio, because it is our own. */
void receiver_mute(bool mute);
/** One line for each number that helps to find a problem. */
void receiver_status(char *text, size_t room);
/** Sends frames from the modulator to the demodulator inside the chip, without the radio. Takes a few seconds. */
void receiver_test(char *text, size_t room);
/** Passes a frame on as if it came from the radio. */
void receiver_sample(const uint8_t *frame, int size);
