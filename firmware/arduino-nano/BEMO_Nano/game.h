/* game.h - THE CONTRACT between the application (menu) and a game.
 * A game never touches registers: it draws through tft.h, reads buttons through input.h,
 * makes noise through sound.h and keeps its score in store.h.  To add a new game, write one
 * file that fills this struct and add it to the list in main.c.                              */
#ifndef GAME_H
#define GAME_H
#include "board.h"
typedef struct {
    const char *name;            /* PROGMEM strings: shown in the menus */
    const char *help;
    void     (*start)(void);     /* new game: reset state and draw the whole screen        */
    bool     (*update)(void);    /* run one pass of the game loop; false = game over        */
    void     (*resume)(void);    /* back from pause: repaint the screen, restart the timers */
    uint16_t (*score)(void);
    uint8_t  hi_slot;            /* index of its high score in EEPROM (store.h)             */
    bool     key_repeat;         /* auto-repeat while a direction is held                   */
} game_t;
extern const game_t GAME_SNAKE;
extern const game_t GAME_TETRIS;
extern const game_t GAME_INVADERS;
#endif
