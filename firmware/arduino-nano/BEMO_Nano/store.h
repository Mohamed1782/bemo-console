/* store.h - EEPROM: one high score per game + the learned D-pad mapping. */
#ifndef STORE_H
#define STORE_H
#include "board.h"
enum { HI_SNAKE, HI_TETRIS, HI_INVADERS, HI_COUNT };
uint16_t store_hi(uint8_t slot);
void     store_hi_set(uint8_t slot, uint16_t v);
bool     store_map_load(uint8_t m[4]);          /* false if nothing valid is saved */
void     store_map_save(const uint8_t m[4]);
#endif
