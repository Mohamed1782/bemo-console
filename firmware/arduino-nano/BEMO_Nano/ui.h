/* ui.h - small shared UI pieces used by the menu and by every game (top bar, overlays,
 * arrow-setup screen, rainbow palette, random numbers).                                    */
#ifndef UI_H
#define UI_H
#include "board.h"
#define PANEL_H 16                                         /* height of the top bar in pixels */
#define MY(v) ((uint16_t)((uint32_t)(v) * TFT_H / 160UL))  /* scale a y position designed for 160 px */

uint16_t rnd(void);                  /* 16-bit xorshift */
void     rnd_stir(void);             /* mix the clock into the generator (call when a game starts) */
uint16_t ui_rainbow(uint16_t i);     /* 8 bright colours */

void ui_panel_draw(uint16_t hi, uint16_t score);   /* top bar:  HI ....   SC .... */
void ui_panel_nums(uint16_t hi, uint16_t score);
void ui_pause(void);
void ui_game_over(uint16_t score, bool new_hi);
void ui_game_over_hint(void);

void ui_calibrate(void);             /* "PRESS UP / DOWN / LEFT / RIGHT" - learns the D-pad wiring */
#endif
