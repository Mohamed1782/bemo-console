#include "timebase.h"
#include "input.h"
#include "power.h"
#include "sound.h"

volatile uint32_t g_ticks;

/* The Arduino core already runs Timer0 as fast-PWM, clk/64 (TOP 255) = 976.56 Hz overflow.
 * We borrow its COMPA match (OCR0A = 128) as our 1 ms heartbeat, without touching the core's ISR. */
void timebase_init(void){ OCR0A = 128; TIFR0 = (1<<OCF0A); T0_IRQ_ON(); }
void timebase_start(void){ OCR0A = 128; TIFR0 = (1<<OCF0A); T0_IRQ_ON(); }
void timebase_stop(void){ T0_IRQ_OFF(); }
uint32_t now(void){
    uint32_t t;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE){ t = g_ticks; }
    return t;
}

ISR(TIMER0_COMPA_vect){
    g_ticks++;
    input_tick();      /* debounce, auto-repeat, blue-button confirm */
    power_tick();      /* idle counter -> dim / sleep request        */
    sound_tick();      /* music sequencer + sound effects            */
}
