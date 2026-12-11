/* power.h - backlight (PWM) and low-power behaviour: dim after 2 min, power-down after 5 min. */
#ifndef POWER_H
#define POWER_H
#include "board.h"
void power_init(void);
void power_activity(void);     /* "the user did something": restart idle timer, full backlight (ISR-safe) */
void power_tick(void);         /* called every tick from the timer ISR */
bool power_sleep_due(void);    /* true once, when the 5 minutes are over */
void power_sleep(void);        /* enter power-down; returns after Blue 1 woke the chip up */
#endif
