/* input.h - BUTTON DRIVER.
 *   D-pad : sampled every tick, debounced, optional auto-repeat -> queue of logical directions
 *   Blue 1: INT0   Blue 2: INT1 (PCINT on Nano) -> interrupt only ARMS a check, the press is
 *           accepted when the pin is still low a few ms later (filters noise and bounce)
 *   The physical->logical D-pad mapping is a table (learned by the arrow-setup screen).       */
#ifndef INPUT_H
#define INPUT_H
#include "board.h"
enum { D_UP, D_DOWN, D_LEFT, D_RIGHT };

void    input_init(void);
void    input_tick(void);                 /* called from the timer ISR */
int8_t  input_dir(void);                  /* next direction event (D_UP..D_RIGHT) or -1 */
bool    input_b1(void);                   /* Blue 1 pressed?  (event is consumed) */
bool    input_b2(void);                   /* Blue 2 pressed?  (event is consumed) */
void    input_flush(void);                /* forget everything pending */
void    input_repeat(bool on);            /* auto-repeat while a direction is held */

uint8_t input_raw(void);                  /* live pins: bit0-3 D-pad, bit4 Blue1, bit5 Blue2 (1 = down) */
void    input_set_map(const uint8_t m[4]);/* m[physical pad bit] = logical direction */
bool    input_blue2_held(void);           /* held ~1 s right now? (used at power-up) */

void    input_arm_wake(void);             /* power.c: prepare INT0 as wake-up source */
void    input_after_wake(void);
#endif
