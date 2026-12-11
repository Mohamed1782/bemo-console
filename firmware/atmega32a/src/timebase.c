#include "timebase.h"
#include "input.h"
#include "power.h"
#include "sound.h"

volatile uint32_t g_ticks;

void timebase_init(void){ T0_START(); T0_IRQ_ON(); }
void timebase_start(void){ TCNT0 = 0; T0_START(); T0_IRQ_ON(); }
void timebase_stop(void){ T0_STOP(); T0_IRQ_OFF(); }
uint32_t now(void){
    uint32_t t;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE){ t = g_ticks; }
    return t;
}

ISR(TIMER0_OVF_vect){
    g_ticks++;
    input_tick();      /* debounce, auto-repeat, blue-button confirm */
    power_tick();      /* idle counter -> dim / sleep request        */
    sound_tick();      /* music sequencer + sound effects            */
}
