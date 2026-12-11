#ifndef REPEATER_CONFIG_H
#define REPEATER_CONFIG_H

/* US keyboard layout, printable ASCII, maximum 80 characters. */
#define REPEAT_TEXT "Continue development"
#define INTERVAL_MINUTES 25UL
#define JITTER_SECONDS 5UL

#if INTERVAL_MINUTES < 1 || INTERVAL_MINUTES > 1440
#error "INTERVAL_MINUTES must be 1..1440"
#endif
#if JITTER_SECONDS >= INTERVAL_MINUTES * 60UL
#error "JITTER_SECONDS must be less than the base interval in seconds"
#endif
#endif
