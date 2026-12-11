#ifndef REPEATER_H
#define REPEATER_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#define MAX_TEXT_LENGTH 80
#define FIRST_ENTRY_DELAY_MS 60000UL
#define KEY_HOLD_MS 15u
#define KEY_GAP_MIN_MS 100u
#define KEY_GAP_MAX_MS 200u

typedef struct { uint8_t modifier, key; } Key;
typedef enum { WAIT_KEY, KEY_DOWN } Phase;
typedef struct {
    const char *text;
    uint32_t base_ms, jitter_ms, rng, since, delay;
    uint16_t gap;
    uint8_t pos, length;
    Phase phase;
    Key report;
    bool valid;
} Repeater;

static inline bool map_ascii(char c, Key *out) {
    const uint8_t ch = (uint8_t)c;
    *out = (Key){0, 0};
    if (ch >= 'a' && ch <= 'z') out->key = 4 + ch - 'a';
    else if (ch >= 'A' && ch <= 'Z') {
        out->key = 4 + ch - 'A'; out->modifier = 2;
    } else if (ch >= '1' && ch <= '9') out->key = 30 + ch - '1';
    else if (ch == '0') out->key = 39;
    else if (ch == ' ') out->key = 44;
    else {
        /* Numeric ASCII values avoid ambiguous quote/backslash literals. */
        static const uint8_t plain[] = {45,61,91,93,92,59,39,96,44,46,47};
        static const uint8_t shifted[] = {95,43,123,125,124,58,34,126,60,62,63};
        static const uint8_t usage[] = {45,46,47,48,49,51,52,53,54,55,56};
        static const uint8_t digit_shift[] = {33,64,35,36,37,94,38,42,40,41};
        for (uint8_t i = 0; i < sizeof plain; ++i) {
            if (ch == plain[i] || ch == shifted[i]) {
                out->key = usage[i];
                out->modifier = ch == shifted[i] ? 2 : 0;
                return true;
            }
        }
        for (uint8_t i = 0; i < sizeof digit_shift; ++i) {
            if (ch == digit_shift[i]) {
                out->key = 30 + i; out->modifier = 2; return true;
            }
        }
        return false;
    }
    return true;
}

static inline uint32_t next_random(Repeater *r) {
    uint32_t x = r->rng;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return r->rng = x;
}

static inline uint32_t cycle_delay(Repeater *r) {
    return r->base_ms - r->jitter_ms +
        next_random(r) % (2UL * r->jitter_ms + 1UL);
}

static inline bool repeater_init(Repeater *r, const char *text,
                                uint32_t base_ms, uint32_t jitter_ms,
                                uint32_t now, uint32_t seed) {
    *r = (Repeater){0};
    if (!text || !base_ms || jitter_ms >= base_ms ||
        base_ms > 86400000UL) return false;
    Key key;
    while (text[r->length]) {
        if (r->length == MAX_TEXT_LENGTH || !map_ascii(text[r->length], &key))
            return false;
        ++r->length;
    }
    if (!r->length) return false;
    r->text = text;
    r->base_ms = base_ms;
    r->jitter_ms = jitter_ms;
    r->rng = seed ? seed : 0x91e10da5UL;
    r->since = now;
    r->delay = FIRST_ENTRY_DELAY_MS;
    r->valid = true;
    return true;
}

/* A USB interruption is not a processor reboot. Keep a pending pause,
 * but abort a partially typed sequence and wait a full repeat interval.
 * Never replay an interrupted entry after just the startup delay.
 */
static inline void repeater_usb_resume(Repeater *r, uint32_t now) {
    if (!r->valid) return;
    if (r->phase == KEY_DOWN || r->pos != 0) {
        r->pos = 0;
        r->phase = WAIT_KEY;
        r->report = (Key){0, 0};
        r->since = now;
        r->delay = cycle_delay(r);
    }
}

/* Called only when an interrupt-IN report can be queued. Every press
 * is followed by a neutral report, including identical adjacent keys.
 * Unsigned subtraction handles the 32-bit millisecond clock rollover.
 */
static inline bool repeater_step(Repeater *r, uint32_t now) {
    if (!r->valid || (uint32_t)(now - r->since) < r->delay) return false;
    r->since = now;
    if (r->phase == KEY_DOWN) {
        r->report = (Key){0, 0};
        r->phase = WAIT_KEY;
        if (r->pos == r->length + 1u) {
            r->pos = 0;
            r->delay = cycle_delay(r);
        } else {
            ++r->pos;
            r->delay = r->gap - KEY_HOLD_MS;
        }
    } else {
        if (r->pos == r->length) r->report = (Key){0, 40}; /* Enter */
        else if (r->pos == r->length + 1u) r->report = (Key){1, 43}; /* Left Ctrl + Tab */
        else map_ascii(r->text[r->pos], &r->report);
        r->gap = KEY_GAP_MIN_MS +
            next_random(r) % (KEY_GAP_MAX_MS - KEY_GAP_MIN_MS + 1u);
        r->phase = KEY_DOWN;
        r->delay = KEY_HOLD_MS;
    }
    return true;
}
#endif
