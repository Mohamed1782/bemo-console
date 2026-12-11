#include "input.h"
#include "timebase.h"
#include "power.h"

#define BTN_CONFIRM_TICKS 8               /* a blue press must stay low this long (~8 ms) */
#define RPT_DELAY         220             /* auto-repeat starts after ~0.22 s ...         */
#define RPT_PERIOD        80              /* ... then one event every ~80 ms              */

static volatile uint8_t  dq[4], dq_h, dq_t;          /* direction queue (ISR writes head, main reads tail) */
static volatile uint8_t  ev_b1, ev_b2, b1_pend, b2_pend, sleeping, repeat_on;
static volatile uint32_t last_b1, last_b2;
static uint8_t lut[4] = {0, 1, 2, 3};                /* physical pad bit -> logical direction */

/* ---------------- external interrupts ---------------- */
static void ints_init(void){
    EICRA = (1<<ISC01)|(1<<ISC11);                   /* INT0, INT1 falling edge */
    EIFR  = (1<<INTF0)|(1<<INTF1);
    EIMSK = (1<<INT0)|(1<<INT1);
}
void input_init(void){ ints_init(); }

ISR(INT0_vect){
    if(sleeping){ INT0_DISABLE(); return; }          /* this IS the wake-up */
    b1_pend = 1;
}
ISR(INT1_vect){ b2_pend = 1; }

/* ---------------- 1 ms job ---------------- */
static inline void push(uint8_t dir){
    uint8_t n = (dq_h + 1) & 3;
    if(n != dq_t){ dq[dq_h] = dir; dq_h = n; }
    power_activity();
}
static inline void b1_event(void){ if(g_ticks - last_b1 > 150){ last_b1 = g_ticks; ev_b1 = 1; power_activity(); } }
static inline void b2_event(void){ if(g_ticks - last_b2 > 150){ last_b2 = g_ticks; ev_b2 = 1; power_activity(); } }

void input_tick(void){
    static uint8_t hist[4], held[4], c1, c2;

    uint8_t pad = DPAD_READ();
    for(uint8_t i = 0; i < 4; i++){
        hist[i] = (hist[i] << 1) | ((pad >> i) & 1);
        if((hist[i] & 0x1F) == 0x0F){                /* 4 stable samples after a released one = new press */
            push(lut[i]); held[i] = 0;
        } else if((hist[i] & 0x0F) == 0x0F){         /* still held */
            if(repeat_on && ++held[i] >= RPT_DELAY){ push(lut[i]); held[i] = RPT_DELAY - RPT_PERIOD; }
        } else held[i] = 0;
    }

    if(b1_pend){                                     /* blue buttons: confirm that the pin STAYS low */
        if(B1_PIN & (1<<B1_BIT)){ b1_pend = 0; c1 = 0; }
        else if(++c1 >= BTN_CONFIRM_TICKS){ b1_pend = 0; c1 = 0; b1_event(); }
    }
    if(b2_pend){
        if(B2_PIN & (1<<B2_BIT)){ b2_pend = 0; c2 = 0; }
        else if(++c2 >= BTN_CONFIRM_TICKS){ b2_pend = 0; c2 = 0; b2_event(); }
    }
}

/* ---------------- API used by the application ---------------- */
int8_t input_dir(void){
    if(dq_t == dq_h) return -1;
    uint8_t v = dq[dq_t]; dq_t = (dq_t + 1) & 3;
    return v;
}
bool input_b1(void){ if(ev_b1){ ev_b1 = 0; return true; } return false; }
bool input_b2(void){ if(ev_b2){ ev_b2 = 0; return true; } return false; }
void input_flush(void){ dq_t = dq_h; ev_b1 = ev_b2 = 0; }
void input_repeat(bool on){ repeat_on = on; }

uint8_t input_raw(void){
    uint8_t k = DPAD_READ();
    if(!(B1_PIN & (1<<B1_BIT))) k |= 0x10;
    if(!(B2_PIN & (1<<B2_BIT))) k |= 0x20;
    return k;
}
void input_set_map(const uint8_t m[4]){
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE){ for(uint8_t i = 0; i < 4; i++) lut[i] = m[i]; }
}
bool input_blue2_held(void){
    for(uint8_t i = 0; i < 20; i++){
        if(B2_PIN & (1<<B2_BIT)) return false;
        _delay_ms(50);
    }
    return true;
}

/* ---------------- power-down support ---------------- */
void input_arm_wake(void){                           /* called with interrupts disabled */
    EIMSK &= ~(1<<INT1);
    EICRA &= ~((1<<ISC01)|(1<<ISC00));               /* INT0 low level: the only mode that wakes power-down */
    EIFR = (1<<INTF0); EIMSK |= (1<<INT0);
    sleeping = 1;
}
void input_after_wake(void){
    sleeping = 0;
    while(!(B1_PIN & (1<<B1_BIT)));                  /* wait for the button to be released */
    _delay_ms(50);
    ints_init();
    b1_pend = b2_pend = 0;
    input_flush();
}
