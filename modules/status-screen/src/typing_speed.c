#include <string.h>

#include "typing_speed.h"

// Averaged over this long: shorter jumps about, longer lags behind
#define WINDOW_SECONDS 8
// A burst counts as at least this long, so its first keys don't read as a sprint
#define MIN_SECONDS 3
// Five characters to a word, 60 seconds to a minute
#define WPM_PER_CHAR_PER_SECOND 12

static struct typing_speed speed;

static uint32_t window[WINDOW_SECONDS];
static uint8_t window_pos;
// Since this burst of typing started, up to WINDOW_SECONDS
static uint8_t elapsed;

static uint16_t bar_sum;
static uint8_t bar_ticks;

bool typing_speed_tick(uint32_t typed) {
    window[window_pos] = typed;
    window_pos = (window_pos + 1) % WINDOW_SECONDS;

    uint32_t chars = 0;
    for (int i = 0; i < WINDOW_SECONDS; i++) {
        chars += window[i];
    }

    if (chars == 0) {
        elapsed = 0;
        speed.wpm = 0;
    } else {
        if (elapsed < WINDOW_SECONDS) {
            elapsed++;
        }
        uint32_t wpm =
            chars * WPM_PER_CHAR_PER_SECOND / (elapsed < MIN_SECONDS ? MIN_SECONDS : elapsed);
        speed.wpm = wpm > UINT8_MAX ? UINT8_MAX : wpm;
    }

    bar_sum += speed.wpm;
    if (++bar_ticks == TYPING_SPEED_BAR_SECONDS) {
        memmove(speed.bars, speed.bars + 1, TYPING_SPEED_BARS - 1);
        speed.bars[TYPING_SPEED_BARS - 1] = bar_sum / TYPING_SPEED_BAR_SECONDS;
        bar_sum = 0;
        bar_ticks = 0;
    }

    if (chars > 0 || bar_sum > 0) {
        return true;
    }
    for (int i = 0; i < TYPING_SPEED_BARS; i++) {
        if (speed.bars[i] > 0) {
            return true;
        }
    }
    bar_ticks = 0;
    return false;
}

const struct typing_speed *typing_speed_get(void) { return &speed; }
