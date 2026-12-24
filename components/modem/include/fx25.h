#pragma once
/*
 * FX.25: Reed-Solomon error correction around an ordinary AX.25 frame.
 * A receiver without FX.25 still finds the frame inside the block.
 * No memory allocation and no hardware, so the same files work on any chip.
 */
#include <stdbool.h>
#include <stdint.h>

#define FX25_BLOCK 255

/** One correlation tag: the sizes of the block that follows it, in bytes. */
typedef struct {
    uint64_t tag;
    uint8_t data;
    uint8_t check;
} fx25_mode_t;

/** The mode whose tag ends at this bit, or NULL. [bits] holds the last 64 bits, the newest one on top. */
const fx25_mode_t *fx25_match(uint64_t bits);

/** The smallest mode with this many check bytes (16, 32 or 64) and room for [data] bytes, or NULL. */
const fx25_mode_t *fx25_choose(int data, int check);

/** Writes the check bytes after the data of [block]. */
void fx25_encode(const fx25_mode_t *mode, uint8_t *block);

/** Repairs [block] in place. Returns the number of wrong bytes, or -1 if there are too many. */
int fx25_correct(const fx25_mode_t *mode, uint8_t *block);
