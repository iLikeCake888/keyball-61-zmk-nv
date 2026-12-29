/*
 * Typing speed for the nice!view's right half: words per minute over the last
 * few seconds, and a short history for the graph. No Zephyr calls, so the
 * tests can build it on the host.
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

// The graph's bars, oldest first, each TYPING_SPEED_BAR_SECONDS long
#define TYPING_SPEED_BARS 17
#define TYPING_SPEED_BAR_SECONDS 2

struct typing_speed {
    uint8_t wpm;
    uint8_t bars[TYPING_SPEED_BARS];
};

// Call once a second with the characters typed since the last call. Returns
// false once the speed and the graph have run down to nothing, when the calls
// can stop until the next key.
bool typing_speed_tick(uint32_t typed);

const struct typing_speed *typing_speed_get(void);
