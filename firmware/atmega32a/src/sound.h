/* sound.h - TWO BUZZERS.  Buzzer 1: Timer1 fast-PWM (mode 14), 50 % duty square wave = melody.
 *                         Buzzer 2: Timer2 CTC toggle = bass (BASS_ON).
 * The music sequencer is stepped from the 1 ms tick; applications only say "music on/off"
 * or "play this effect".                                                                       */
#ifndef SOUND_H
#define SOUND_H
#include "board.h"
typedef enum { SFX_NONE = 0, SFX_EAT, SFX_DIE, SFX_LINE, SFX_SHOT, SFX_HIT } sfx_t;
void sound_init(void);
void sound_tick(void);            /* called from the timer ISR */
void sound_music(bool on);
void sound_sfx(sfx_t s);
void sound_off(void);             /* hard stop (interrupts must be disabled) */
#endif
