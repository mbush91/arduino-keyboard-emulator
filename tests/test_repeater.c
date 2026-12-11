#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../firmware/repeater.h"

static void test_mapping(void) {
    Key k;
    for (int c = 32; c <= 126; ++c) {
        assert(map_ascii((char)c, &k));
        assert(k.key != 0);
        assert(k.modifier == 0 || k.modifier == 2);
    }
    assert(map_ascii('A', &k) && k.key == 4 && k.modifier == 2);
    assert(map_ascii('z', &k) && k.key == 29 && k.modifier == 0);
    assert(map_ascii('!', &k) && k.key == 30 && k.modifier == 2);
    assert(map_ascii(')', &k) && k.key == 39 && k.modifier == 2);
    assert(map_ascii('?', &k) && k.key == 56 && k.modifier == 2);
    assert(map_ascii(92, &k) && k.key == 49 && k.modifier == 0);
    assert(!map_ascii('\n', &k));
    assert(!map_ascii((char)0xff, &k));
}

static void test_sequence(uint32_t start) {
    Repeater r;
    assert(repeater_init(&r, "Aa!", 1000, 200, start, 42));
    const Key expected[] = {{2,4},{0,4},{2,30},{0,40},{1,43}};
    uint32_t last_press = 0, last_cycle_release = start;
    unsigned presses = 0, releases = 0;
    for (uint32_t elapsed = 0; elapsed < 100000; ++elapsed) {
        uint32_t now = start + elapsed;
        if (!repeater_step(&r, now)) continue;
        if (r.report.key) {
            assert(presses == releases);
            unsigned idx = presses % (sizeof expected / sizeof expected[0]);
            assert(r.report.key == expected[idx].key);
            assert(r.report.modifier == expected[idx].modifier);
            if (idx) {
                assert(now - last_press >= 100 && now - last_press <= 200);
            } else if (!presses) {
                assert(now - start == 60000UL);
            } else {
                assert(now - last_cycle_release >= 800);
                assert(now - last_cycle_release <= 1200);
            }
            last_press = now;
            ++presses;
        } else {
            assert(presses == releases + 1);
            assert(!r.report.modifier);
            assert(now - last_press == KEY_HOLD_MS);
            ++releases;
            if (releases % (sizeof expected / sizeof expected[0]) == 0) last_cycle_release = now;
        }
    }
    assert(presses > 100);
}

static void test_config(void) {
    Repeater r;
    char long_text[82];
    memset(long_text, 'x', sizeof long_text);
    long_text[81] = 0;
    assert(!repeater_init(&r, long_text, 1000, 0, 0, 1));
    assert(!repeater_step(&r, 10000));
    long_text[80] = 0;
    assert(repeater_init(&r, long_text, 1000, 0, 0, 1));
    assert(!repeater_init(&r, "", 1000, 0, 0, 1));
    assert(!repeater_init(&r, "a\n", 1000, 0, 0, 1));
    assert(!repeater_init(&r, "a", 1000, 1000, 0, 1));
    assert(repeater_init(&r, "a", 1000, 0, 0, 0));
    assert(!repeater_step(&r, 59999));
    assert(repeater_step(&r, 60000) && r.report.key == 4);
    assert(repeater_init(&r, "a", 1000, 0, 1001, 1));
    assert(!r.report.key && !repeater_step(&r, 61000));
    assert(repeater_step(&r, 61001) && r.report.key == 4);
}

static void test_restart_after_shortcut(void) {
    Repeater r;
    assert(repeater_init(&r, "x", 1000, 0, 0, 42));
    assert(!repeater_step(&r, 59999));
    assert(repeater_step(&r, 60000) && r.report.key == 27);
    assert(repeater_step(&r, 60000 + KEY_HOLD_MS) && !r.report.key);
    uint32_t now = r.since + r.delay;
    assert(repeater_step(&r, now) && r.report.key == 40 && !r.report.modifier);
    assert(repeater_step(&r, now + KEY_HOLD_MS) && !r.report.key);
    now = r.since + r.delay;
    assert(repeater_step(&r, now) && r.report.key == 43 && r.report.modifier == 1);
    assert(repeater_init(&r, "x", 1000, 0, now, 42));
    assert(!r.report.key && !r.report.modifier);
    assert(!repeater_step(&r, now + 59999));
    assert(repeater_step(&r, now + 60000) && r.report.key == 27 && !r.report.modifier);
}

static void test_fixed_startup(void) {
    Repeater r;
    const uint32_t intervals[] = {1000, 60000, 600000, 86400000};
    const uint32_t start = UINT32_MAX - 30000UL;
    for (unsigned i = 0; i < sizeof intervals / sizeof intervals[0]; ++i) {
        for (uint32_t seed = 0; seed < 10; ++seed) {
            uint32_t base = intervals[i], jitter = base / 4;
            assert(repeater_init(&r, "a", base, jitter, start, seed));
            assert(!repeater_step(&r, (uint32_t)(start + 59999UL)));
            assert(repeater_step(&r, (uint32_t)(start + 60000UL)) && r.report.key == 4);
            /* Finish character, Enter and Ctrl+Tab. */
            for (unsigned j = 0; j < 5; ++j)
                assert(repeater_step(&r, r.since + r.delay));
            assert(!r.report.key && !r.report.modifier);
            assert(r.delay >= base - jitter && r.delay <= base + jitter);
            uint32_t due = r.since + r.delay;
            assert(!repeater_step(&r, due - 1));
            assert(repeater_step(&r, due) && r.report.key == 4);
        }
    }
}

static void test_usb_resume_25_minutes(void) {
    Repeater r;
    assert(repeater_init(&r, "a", 25UL * 60000UL, 5000UL, 0, 42));
    repeater_usb_resume(&r, 30000);
    assert(!repeater_step(&r, 59999));
    assert(repeater_step(&r, 60000) && r.report.key == 4);
    for (unsigned j = 0; j < 5; ++j)
        assert(repeater_step(&r, r.since + r.delay));
    uint32_t released = r.since, interval = r.delay;
    assert(interval >= 1495000UL && interval <= 1505000UL);
    for (uint32_t minute = 1; minute <= 24; ++minute) {
        uint32_t now = released + minute * 60000UL;
        repeater_usb_resume(&r, now);
        assert(r.since == released && r.delay == interval);
        assert(!repeater_step(&r, now));
    }
    assert(!repeater_step(&r, released + interval - 1));
    assert(repeater_step(&r, released + interval) && r.report.key == 4);
    /* Interruption mid-entry releases keys and schedules a new full pause. */
    uint32_t interrupted = released + interval + 1;
    repeater_usb_resume(&r, interrupted);
    assert(!r.report.key && !r.report.modifier && !r.pos);
    assert(r.since == interrupted);
    assert(r.delay >= 1495000UL && r.delay <= 1505000UL);
    assert(!repeater_step(&r, interrupted + 60000UL));
}

static void test_jitter(void) {
    Repeater r;
    assert(repeater_init(&r, "x", 60000, 5000, 0, 123));
    uint32_t low = 65000, high = 55000;
    for (unsigned i = 0; i < 20000; ++i) {
        uint32_t delay = cycle_delay(&r);
        assert(delay >= 55000 && delay <= 65000);
        if (delay < low) low = delay;
        if (delay > high) high = delay;
    }
    assert(low < 55100 && high > 64900);
}

int main(void) {
    test_mapping();
    test_sequence(0);
    test_sequence(UINT32_MAX - 500);
    test_config();
    test_restart_after_shortcut();
    test_fixed_startup();
    test_usb_resume_25_minutes();
    test_jitter();
    puts("All repeater tests passed");
    return 0;
}
