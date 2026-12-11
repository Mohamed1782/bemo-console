/* main.c - APPLICATION LAYER: start-up, the BEMO menu, the per-game menu, and the loop that
 * runs the chosen game.  Nothing here touches a register: it only calls the drivers
 * (tft, input, sound, power, store) and the games (through game.h).
 *
 *   BEMO menu --B1--> game --B2--> game menu --B2--> BEMO menu
 *       |  B2 = reset the high score of the highlighted game        (B1 in the game = pause)
 */
#include "board.h"
#include "tft.h"
#include "input.h"
#include "sound.h"
#include "power.h"
#include "store.h"
#include "timebase.h"
#include "ui.h"
#include "game.h"

#define NGAMES 3
static const game_t *const GAMES[NGAMES] = { &GAME_SNAKE, &GAME_TETRIS, &GAME_INVADERS };
enum { ST_MAIN, ST_PLAY, ST_PAUSE, ST_GMENU, ST_OVER };

static uint8_t        state;
static uint8_t        sel;               /* highlighted entry of the BEMO menu */
static const game_t  *game;              /* game being played / shown in the game menu */
static uint32_t       t_over;
static uint16_t       hi_start, hi_saved;   /* high score when the game began / last value written to EEPROM */
static bool           hint_shown;

/* ---------------- shared look of the menus ---------------- */
#define HINT1 (TFT_H - 28)
#define HINT2 (TFT_H - 16)

static void stripes(void){                                          /* rainbow stripes top and bottom */
    for(uint8_t i = 0; i < 8; i++){
        tft_fill(i * (TFT_W / 8), 0,         TFT_W / 8, 4, ui_rainbow(i));
        tft_fill(i * (TFT_W / 8), TFT_H - 4, TFT_W / 8, 4, ui_rainbow(7 - i));
    }
}
static void rainbow_title(uint16_t y, const char *p, uint8_t scale){   /* PROGMEM string, one colour per letter */
    uint8_t n = strlen_P(p);
    uint16_t x = (TFT_W - n * 6 * scale) / 2;
    for(uint8_t i = 0; i < n; i++, x += 6 * scale)
        tft_char(x, y, pgm_read_byte(&p[i]), scale, ui_rainbow(i + 1), C_NAVY);
}

/* ---------------- BEMO menu ---------------- */
#define TITLE_S ((TFT_W / 24 > 8) ? 8 : TFT_W / 24)               /* "BEMO" = 4 letters x 6 px x scale */
#define RY0     MY(62)
#define RP      ((HINT1 - 6 - RY0) / NGAMES)                      /* distance between rows */
#define ROW_H   (((RP - 4) > 30) ? 30 : (RP - 4))
#define ROW_S   ((ROW_H >= 24) ? 2 : 1)

static void main_row(uint8_t i, bool selected){
    uint16_t y = RY0 + i * RP, bg = selected ? C_PANEL : C_NAVY;
    if(selected) tft_box(10, y, TFT_W - 20, ROW_H, C_CYAN, bg);
    else         tft_fill(10, y, TFT_W - 20, ROW_H, bg);
    tft_text_P(14, y + (ROW_H - 7 * ROW_S) / 2, GAMES[i]->name, ROW_S, selected ? C_YELLOW : C_WHITE, bg);
    TXT(TFT_W - 58, y + (ROW_H - 7) / 2, "HI", 1, C_ORANGE, bg);
    tft_number(TFT_W - 40, y + (ROW_H - 7) / 2, store_hi(GAMES[i]->hi_slot), 4, 1, C_YELLOW, bg);
}
static void main_draw(void){
    tft_fill(0, 0, TFT_W, TFT_H, C_NAVY);
    stripes();
    rainbow_title(MY(14), PSTR("BEMO"), TITLE_S);
    TXTC(MY(52), "RETRO ARCADE", 1, C_GREY, C_NAVY);
    for(uint8_t i = 0; i < NGAMES; i++) main_row(i, i == sel);
    TXTC(HINT1, "UP/DOWN CHOOSE  BLUE1 PLAY", 1, C_CYAN, C_NAVY);
    TXTC(HINT2, "BLUE 2: RESET HI SCORE", 1, C_GREY, C_NAVY);
}
static void to_main(void){
    state = ST_MAIN; sound_music(true); input_repeat(false); input_flush();
    main_draw();
}

/* ---------------- game menu (B2 from inside a game) ---------------- */
#define NS_HI ((TFT_W >= 150) ? 3 : 2)
static void gmenu_draw(void){
    tft_fill(0, 0, TFT_W, TFT_H, C_NAVY);
    stripes();
    uint8_t n = strlen_P(game->name);
    uint8_t s = TFT_W / (n * 6); if(s > 5) s = 5;
    uint16_t y = MY(24);
    rainbow_title(y, game->name, s);
    y += 7 * s + 16;
    tft_text_center_P(y, game->help, 1, C_GREY, C_NAVY);
    y += 28;
    TXTC(y, "HI SCORE", 1, C_ORANGE, C_NAVY);
    tft_number((TFT_W - 24 * NS_HI) / 2, y + 12, store_hi(game->hi_slot), 4, NS_HI, C_YELLOW, C_NAVY);
    TXTC(HINT1, "BLUE 1: NEW GAME", 1, C_CYAN, C_NAVY);
    TXTC(HINT2, "BLUE 2: BACK TO BEMO", 1, C_GREY, C_NAVY);
}
static void to_gmenu(void){
    state = ST_GMENU; sound_music(true); input_repeat(false); input_flush();
    gmenu_draw();
}

/* ---------------- play / pause / game over ---------------- */
static void play(const game_t *g){
    game = g;
    rnd_stir();
    input_repeat(g->key_repeat);
    hi_start = hi_saved = store_hi(g->hi_slot);
    g->start();
    sound_music(true);
    state = ST_PLAY;
}
/* a new record is written to EEPROM the moment it is reached, so it survives a power-off at ANY time
 * (not only at game over). It only writes when the score really beats the saved one. */
static void save_record(void){
    uint16_t s = game->score();
    if(s > hi_saved){ hi_saved = s; store_hi_set(game->hi_slot, s); }
}
static void game_over(void){
    sound_music(false);
    sound_sfx(SFX_DIE);
    save_record();
    uint16_t s = game->score();
    bool new_hi = (s > hi_start);
    ui_game_over(s, new_hi);
    state = ST_OVER; t_over = now(); hint_shown = false;
    input_flush();
}

void bemo_main(void){
    board_init();
    timebase_init();
    sound_init();
    input_init();
    power_init();
    tft_init();

    uint8_t map[4] = {0, 1, 2, 3};                                  /* default until the arrow setup has run */
    bool have_map = store_map_load(map);
    input_set_map(map);
    sei();
    if(!have_map || input_blue2_held()) ui_calibrate();             /* first boot, or hold Blue 2 while powering on */

    to_main();
    uint32_t t_fix = 0;
    for(;;){
        if(now() - t_fix >= REFRESH_TICKS){ t_fix = now(); tft_refresh(); }
        if(power_sleep_due()){ power_sleep(); to_main(); continue; }

        switch(state){
        case ST_MAIN: {
            int8_t d;
            while((d = input_dir()) >= 0){
                if(d == D_UP || d == D_DOWN){
                    main_row(sel, false);
                    sel = (d == D_DOWN) ? (sel + 1) % NGAMES : (sel + NGAMES - 1) % NGAMES;
                    main_row(sel, true);
                }
            }
            if(input_b2()){ store_hi_set(GAMES[sel]->hi_slot, 0); sound_sfx(SFX_EAT); main_row(sel, true); }
            if(input_b1()) play(GAMES[sel]);
            break;
        }
        case ST_PLAY:
            if(input_b2()){ to_gmenu(); break; }
            if(input_b1()){ state = ST_PAUSE; sound_music(false); ui_pause(); break; }
            if(!game->update()) game_over();
            else save_record();
            break;

        case ST_PAUSE:
            if(input_b2()){ to_gmenu(); break; }
            if(input_b1()){ input_flush(); game->resume(); sound_music(true); state = ST_PLAY; }
            break;

        case ST_GMENU:
            if(input_b1()) play(game);
            else if(input_b2()) to_main();
            break;

        case ST_OVER:
            if(now() - t_over <= 1500){ input_flush(); break; }     /* ignore buttons for 1.5 s */
            if(!hint_shown){ hint_shown = true; ui_game_over_hint(); }
            if(input_b1()) play(game);
            else if(input_b2()) to_gmenu();
            break;
        }
    }
}
