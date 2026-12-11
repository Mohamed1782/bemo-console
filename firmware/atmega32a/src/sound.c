#include "sound.h"

static const uint16_t NOTE_HZ[] PROGMEM = {
    0,110,131,147,165,175,196,220,262,294,330,349,392,440,494,523,587,659,698,784,880
};
/* melody: Korobeiniki (public-domain folk tune), 32 eighth-note steps, values = index in NOTE_HZ */
static const uint8_t MEL[32] PROGMEM = {
    17,17,14,15,16,16,15,14,   13,13,13,15,17,17,16,15,
    14,14,14,15,16,16,17,17,   15,15,13,13,13,13, 0, 0
};
#if BASS_ON
static const uint8_t BAS[32] PROGMEM = {
     1, 4, 1, 4, 1, 4, 1, 4,    1, 4, 1, 4, 1, 4, 1, 4,
     4,10, 4,10, 4,10, 4,10,    1, 7, 1, 7, 1, 7, 0, 0
};
#endif
static const uint16_t TUNE_EAT[]  PROGMEM = {1047,1319,1568,0};
static const uint16_t TUNE_DIE[]  PROGMEM = {392,370,330,311,262,247,196,0};
static const uint16_t TUNE_LINE[] PROGMEM = {784,988,1175,1568,0};
static const uint16_t TUNE_SHOT[] PROGMEM = {1760,0};
static const uint16_t TUNE_HIT[]  PROGMEM = {220,165,0};

#define STEP_TICKS 130            /* length of one melody step */
#define GATE_TICKS 100            /* note-off point inside a step -> staccato */

static volatile bool    music_on;
static volatile uint8_t sfx_req;
static bool     music_running;
static uint8_t  m_step, m_sub;
static const uint16_t *sfx_ptr;
static uint16_t sfx_left, sfx_len;

/* ---- hardware: frequency -> timer registers ---- */
static void ch1_set(uint16_t f){                       /* Timer1: ICR1 = TOP, OCR1A = TOP/2 */
    if(!f){ TCCR1A &= ~(1<<COM1A1); BUZ1_PORT &= ~(1<<BUZ1_BIT); return; }
    uint16_t top = (uint16_t)(2000000UL / f) - 1;      /* 16 MHz / 8 / f */
    TCNT1 = 0;
    ICR1 = top; OCR1A = top >> 1;
    TCCR1A |= (1<<COM1A1);
}
static void ch2_set(uint16_t f){                       /* Timer2: CTC, output toggles on match */
    uint8_t cs = 0, ocr = 0;
    if(f){
        if(f < 123){ cs = (1<<CS22)|(1<<CS21)|(1<<CS20); ocr = (uint8_t)(7812UL  / f - 1); }   /* /1024 */
        else       { cs = (1<<CS22)|(1<<CS21);           ocr = (uint8_t)(31250UL / f - 1); }   /* /256  */
    }
    if(!f){ TCCR2 = (1<<WGM21); BUZ2_PORT &= ~(1<<BUZ2_BIT); return; }
    OCR2 = ocr; TCNT2 = 0;
    TCCR2 = (1<<WGM21)|(1<<COM20)|cs;
}

void sound_init(void){
    TCCR1A = (1<<WGM11);                               /* mode 14: fast PWM, TOP = ICR1 */
    TCCR1B = (1<<WGM13)|(1<<WGM12)|(1<<CS11);          /* clock / 8 */
    ch2_set(0);
}
void sound_music(bool on){ music_on = on; }
void sound_sfx(sfx_t s){ sfx_req = s; }
void sound_off(void){
    music_on = false; music_running = false; sfx_ptr = 0;
    ch1_set(0); ch2_set(0);
}

static inline uint16_t note(uint8_t idx){ return pgm_read_word(&NOTE_HZ[idx]); }

void sound_tick(void){
    if(sfx_req){                                       /* start a sound effect on buzzer 1 */
        switch(sfx_req){
        case SFX_EAT:  sfx_ptr = TUNE_EAT;  sfx_len = 45;  break;
        case SFX_DIE:  sfx_ptr = TUNE_DIE;  sfx_len = 130; break;
        case SFX_SHOT: sfx_ptr = TUNE_SHOT; sfx_len = 14;  break;
        case SFX_HIT:  sfx_ptr = TUNE_HIT;  sfx_len = 70;  break;
        default:       sfx_ptr = TUNE_LINE; sfx_len = 40;  break;
        }
        sfx_left = 0; sfx_req = 0;
    }
    if(!sfx_ptr && !music_on && !music_running) return;

    if(sfx_ptr){
        if(sfx_left == 0){
            uint16_t f = pgm_read_word(sfx_ptr++);
            if(!f){ sfx_ptr = 0; ch1_set(0); }
            else  { ch1_set(f); sfx_left = sfx_len; }
        }
        if(sfx_left) sfx_left--;
    }
    bool busy = (sfx_ptr != 0);

    if(music_on){
        if(!music_running){ music_running = true; m_step = 0; m_sub = 0; }
        if(m_sub == 0){
#if BASS_ON
            ch2_set(note(pgm_read_byte(&BAS[m_step])));
#endif
            if(!busy) ch1_set(note(pgm_read_byte(&MEL[m_step])));
        } else if(m_sub == GATE_TICKS){
#if BASS_ON
            ch2_set(0);
#endif
            if(!busy) ch1_set(0);
        }
        if(++m_sub >= STEP_TICKS){ m_sub = 0; m_step = (m_step + 1) & 31; }
    } else if(music_running){
        music_running = false;
#if BASS_ON
        ch2_set(0);
#endif
        if(!busy) ch1_set(0);
    }
}
