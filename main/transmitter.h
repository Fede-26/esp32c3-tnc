#pragma once
/* The PTT and the audio to the radio. */
#include <stdbool.h>
#include <stdint.h>

/** The first thing to do after a restart. */
void transmitter_release(void);
void transmitter_start(void);
/** Puts a frame in the queue. False if the queue is full. */
bool transmitter_send(const uint8_t *frame, int size);
bool transmitter_on(void);
/** For the KISS commands: they last until a restart. */
extern volatile int kiss_delay, kiss_persistence, kiss_slot, kiss_duplex;
