#include "power.h"
#include "tft.h"
#include "sound.h"
#include "input.h"
#include "timebase.h"

static volatile uint32_t idle;
static volatile uint8_t  sleep_req;

/* full brightness = plain DC level (no PWM, no flicker); PWM is only used to dim */
static inline void backlight_full(void){ BL_TCCR &= ~(1<<BL_COM_BIT); BL_PORT |= (1<<BL_BIT); }
static inline void backlight_dim (void){ BL_OCR = BL_DIM;             BL_TCCR |= (1<<BL_COM_BIT); }

void power_init(void){ backlight_full(); }

void power_activity(void){
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE){ idle = 0; backlight_full(); }
}

void power_tick(void){
    if(idle < IDLE_SLEEP_TICKS){
        idle++;
        if(idle == IDLE_DIM_TICKS)        backlight_dim();
        else if(idle == IDLE_SLEEP_TICKS) sleep_req = 1;
    }
}

bool power_sleep_due(void){
    if(!sleep_req) return false;
    sleep_req = 0;
    return true;
}

void power_sleep(void){
    sound_music(false);
    _delay_ms(20);                          /* let the tick ISR silence the buzzers */
    tft_sleep();
    cli();
    timebase_stop();
    BL_TCCR &= ~(1<<BL_COM_BIT);            /* PWM off ... */
    BL_PORT &= ~(1<<BL_BIT);                /* ... backlight fully off */
    sound_off();
    input_arm_wake();                       /* only INT0 (low level) can wake power-down */
    set_sleep_mode(SLEEP_MODE_PWR_DOWN);
    sleep_enable();
    sei();
    sleep_cpu();                            /* ---- zzz ... until Blue 1 is pressed ---- */
    sleep_disable();
    input_after_wake();
    timebase_start();
    backlight_full();
    idle = 0;
    tft_init();                             /* panel lost its configuration in sleep */
}
