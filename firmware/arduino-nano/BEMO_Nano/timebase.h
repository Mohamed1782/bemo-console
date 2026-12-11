/* timebase.h - TIMER0: free-running 976 Hz tick.  The overflow ISR is the "heartbeat" that
 * calls the periodic jobs of the other drivers (buttons, power timers, music).             */
#ifndef TIMEBASE_H
#define TIMEBASE_H
#include "board.h"
extern volatile uint32_t g_ticks;     /* ~1.024 ms per tick */
void     timebase_init(void);
void     timebase_start(void);
void     timebase_stop(void);
uint32_t now(void);                   /* atomic read of g_ticks */
#endif
