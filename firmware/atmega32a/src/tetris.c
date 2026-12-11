/* tetris.c - TETRIS.  Pure game logic + drawing through tft.h.  No registers in this file.
 * Controls: LEFT/RIGHT move, DOWN soft-drop, UP rotate.  (Blue 1 pause, Blue 2 menu: done by main.c) */
#include "game.h"
#include "tft.h"
#include "ui.h"
#include "input.h"
#include "sound.h"
#include "store.h"
#include "timebase.h"

#define TW 10                                   /* board: 10 columns x 20 rows */
#define TH 20
#if DISPLAY_PROFILE == 1
  #define TCELL 7
  #define BX0   3
#elif DISPLAY_PROFILE == 2
  #define TCELL 12
  #define BX0   4
#else
  #define TCELL 11
  #define BX0   8
#endif
#define BW     (TW * TCELL)
#define BH     (TH * TCELL)
#define BY0    (PANEL_H + (TFT_H - PANEL_H - BH) / 2)
#define SIDE_X (BX0 + BW + 8)                   /* right-hand info column */
#define PCELL  (TCELL * 2 / 3)                  /* cell size of the "next piece" preview */
#define Y_LV   (BY0 + 14 + 4 * PCELL + 12)
#define Y_LN   (Y_LV + 30)

/* the 7 pieces, 4 rotations each, as a 4x4 bit mask (bit 15 = top-left cell) */
static const uint16_t SHAPE[7][4] PROGMEM = {
    {0x0F00, 0x2222, 0x00F0, 0x4444},           /* I */
    {0x6600, 0x6600, 0x6600, 0x6600},           /* O */
    {0x4E00, 0x4640, 0x0E40, 0x4C40},           /* T */
    {0x6C00, 0x4620, 0x06C0, 0x8C40},           /* S */
    {0xC600, 0x2640, 0x0C60, 0x4C80},           /* Z */
    {0x8E00, 0x6440, 0x0E20, 0x44C0},           /* J */
    {0x2E00, 0x4460, 0x0E80, 0xC440},           /* L */
};
static const uint16_t COLOR[7] PROGMEM = { 0x07FF, 0xFFE0, 0x901F, 0x07E0, 0xF800, 0x041F, 0xFD20 };
static const uint8_t  POINTS[5] PROGMEM = { 0, 10, 30, 50, 80 };      /* 0..4 lines at once */

static uint8_t  board[TH][TW];                  /* 0 = empty, else piece type + 1 */
static uint8_t  p_type, p_rot, next_type;       /* falling piece */
static int8_t   p_x, p_y;
static uint16_t score, lines;
static uint8_t  level;
static uint32_t t_fall;
static uint8_t  bag[7], bag_i = 7;

static inline uint16_t mask(uint8_t t, uint8_t r){ return pgm_read_word(&SHAPE[t][r]); }
static inline uint16_t color(uint8_t t){ return pgm_read_word(&COLOR[t]); }
static inline bool has(uint16_t m, uint8_t i){ return m & (0x8000u >> i); }

/* ---------------- piece generator: "7-bag" (every piece once per 7) ---------------- */
static uint8_t bag_next(void){
    if(bag_i >= 7){
        for(uint8_t i = 0; i < 7; i++) bag[i] = i;
        for(uint8_t i = 6; i > 0; i--){ uint8_t j = rnd() % (i + 1), t = bag[i]; bag[i] = bag[j]; bag[j] = t; }
        bag_i = 0;
    }
    return bag[bag_i++];
}

/* ---------------- rules ---------------- */
static bool fits(uint8_t t, uint8_t r, int8_t x, int8_t y){
    uint16_t m = mask(t, r);
    for(uint8_t i = 0; i < 16; i++) if(has(m, i)){
        int8_t cx = x + (i & 3), cy = y + (i >> 2);
        if(cx < 0 || cx >= TW || cy >= TH) return false;
        if(cy >= 0 && board[cy][cx]) return false;
    }
    return true;
}
static uint16_t fall_ticks(void){ uint16_t f = 800 - level * 55; return (f < 100) ? 100 : f; }

/* ---------------- drawing ---------------- */
static void tcell(int8_t c, int8_t r, uint8_t t_plus1){          /* one board cell: 0 = background */
    if(r < 0) return;
    uint16_t x = BX0 + c * TCELL, y = BY0 + r * TCELL;
    tft_fill(x, y, TCELL, TCELL, ((r ^ c) & 1) ? C_BG_A : C_BG_B);
    if(t_plus1) tft_fill(x + 1, y + 1, TCELL - 2, TCELL - 2, color(t_plus1 - 1));
}
static void board_row(uint8_t r){                                 /* whole row streamed in one window = fast */
    tft_begin(BX0, BY0 + r * TCELL, BW, TCELL);
    for(uint8_t py = 0; py < TCELL; py++)
        for(uint8_t c = 0; c < TW; c++){
            uint16_t bg = ((r ^ c) & 1) ? C_BG_A : C_BG_B;
            uint8_t v = board[r][c];
            if(!v || py == 0 || py == TCELL - 1) tft_push(bg, TCELL);
            else { tft_push(bg, 1); tft_push(color(v - 1), TCELL - 2); tft_push(bg, 1); }
        }
    tft_end();
}
/* move a piece on screen: erase cells that are no longer covered, draw cells that are new */
static void paint(uint16_t m0, int8_t x0, int8_t y0, uint16_t m1, int8_t x1, int8_t y1, uint8_t t_plus1){
    for(uint8_t i = 0; i < 16; i++) if(has(m0, i)){
        int8_t cx = x0 + (i & 3), cy = y0 + (i >> 2), nx = cx - x1, ny = cy - y1;
        bool keep = nx >= 0 && nx < 4 && ny >= 0 && ny < 4 && has(m1, ny * 4 + nx);
        if(!keep) tcell(cx, cy, 0);
    }
    for(uint8_t i = 0; i < 16; i++) if(has(m1, i)){
        int8_t cx = x1 + (i & 3), cy = y1 + (i >> 2), nx = cx - x0, ny = cy - y0;
        bool had = nx >= 0 && nx < 4 && ny >= 0 && ny < 4 && has(m0, ny * 4 + nx);
        if(!had) tcell(cx, cy, t_plus1);
    }
}
static void draw_next(void){
    tft_fill(SIDE_X, BY0 + 10, 4 * PCELL + 4, 4 * PCELL + 4, C_PANEL);
    uint16_t m = mask(next_type, 0);
    for(uint8_t i = 0; i < 16; i++) if(has(m, i))
        tft_fill(SIDE_X + 2 + (i & 3) * PCELL, BY0 + 12 + (i >> 2) * PCELL, PCELL - 1, PCELL - 1, color(next_type));
}
static void draw_stats(void){
    tft_number(SIDE_X, Y_LV + 10, level + 1, 2, 1, C_WHITE, C_NAVY);
    tft_number(SIDE_X, Y_LN + 10, lines,     3, 1, C_WHITE, C_NAVY);
}
static void draw_all(void){
    ui_panel_draw(store_hi(HI_TETRIS), score);
    tft_fill(0, PANEL_H, TFT_W, TFT_H - PANEL_H, C_NAVY);
    tft_fill(BX0 - 2, BY0 - 2, BW + 4, BH + 4, C_CYAN);           /* frame */
    for(uint8_t r = 0; r < TH; r++) board_row(r);
    TXT(SIDE_X, BY0,  "NEXT",  1, C_ORANGE, C_NAVY);
    TXT(SIDE_X, Y_LV, "LEVEL", 1, C_ORANGE, C_NAVY);
    TXT(SIDE_X, Y_LN, "LINES", 1, C_ORANGE, C_NAVY);
    draw_next();
    draw_stats();
    paint(0, 0, 0, mask(p_type, p_rot), p_x, p_y, p_type + 1);
}

/* ---------------- moves ---------------- */
static bool try_move(int8_t dx, int8_t dy, int8_t drot){
    uint8_t nr = (p_rot + drot) & 3;
    int8_t nx = p_x + dx, ny = p_y + dy;
    if(!fits(p_type, nr, nx, ny)) return false;
    paint(mask(p_type, p_rot), p_x, p_y, mask(p_type, nr), nx, ny, p_type + 1);
    p_rot = nr; p_x = nx; p_y = ny;
    return true;
}
static void rotate(void){                       /* simple wall kicks: try shifting 0, -1, +1, -2, +2 */
    static const int8_t KICK[5] = {0, -1, 1, -2, 2};
    for(uint8_t k = 0; k < 5; k++) if(try_move(KICK[k], 0, 1)) return;
}

static bool spawn(void){                        /* false = no room: game over */
    p_type = next_type; next_type = bag_next();
    p_rot = 0; p_x = 3; p_y = 0;
    t_fall = now() + fall_ticks();
    return fits(p_type, p_rot, p_x, p_y);
}

static bool lock_piece(void){                   /* returns false when the game is over */
    uint16_t m = mask(p_type, p_rot);
    for(uint8_t i = 0; i < 16; i++) if(has(m, i)){
        int8_t cx = p_x + (i & 3), cy = p_y + (i >> 2);
        if(cy >= 0) board[cy][cx] = p_type + 1;
    }
    uint8_t cleared = 0; int8_t lowest = -1;     /* remove full rows, bottom to top */
    for(int8_t r = TH - 1; r >= 0; ){
        bool full = true;
        for(uint8_t c = 0; c < TW; c++) if(!board[r][c]){ full = false; break; }
        if(!full){ r--; continue; }
        if(lowest < 0) lowest = r;
        for(int8_t rr = r; rr > 0; rr--) memcpy(board[rr], board[rr - 1], TW);
        memset(board[0], 0, TW);
        cleared++;                               /* same r again: a new row fell into it */
    }
    if(cleared){
        for(int8_t r = 0; r <= lowest; r++) board_row(r);          /* only the rows that changed */
        score += pgm_read_byte(&POINTS[cleared]) * (level + 1);
        lines += cleared;
        level = lines / 10; if(level > 14) level = 14;
        sound_sfx(SFX_LINE);
        ui_panel_nums(store_hi(HI_TETRIS), score);
        draw_stats();
    }
    if(!spawn()) return false;
    paint(0, 0, 0, mask(p_type, p_rot), p_x, p_y, p_type + 1);
    draw_next();
    return true;
}

/* ---------------- game interface ---------------- */
static void tetris_start(void){
    memset(board, 0, sizeof board);
    score = 0; lines = 0; level = 0; bag_i = 7;
    next_type = bag_next();
    spawn();
    input_flush();
    draw_all();
}

static bool tetris_update(void){
    int8_t d;
    while((d = input_dir()) >= 0){
        switch(d){
        case D_LEFT:  try_move(-1, 0, 0); break;
        case D_RIGHT: try_move( 1, 0, 0); break;
        case D_UP:    rotate(); break;
        default:                                               /* soft drop */
            if(try_move(0, 1, 0)) t_fall = now() + fall_ticks();
            else if(!lock_piece()) return false;
            break;
        }
    }
    if((int32_t)(now() - t_fall) >= 0){                        /* gravity */
        t_fall = now() + fall_ticks();
        if(!try_move(0, 1, 0) && !lock_piece()) return false;
    }
    return true;
}
static void tetris_resume(void){ draw_all(); t_fall = now() + fall_ticks(); }
static uint16_t tetris_score(void){ return score; }

static const char NAME[] PROGMEM = "TETRIS";
static const char HELP[] PROGMEM = "L/R MOVE UP ROTATE DOWN DROP";
const game_t GAME_TETRIS = { NAME, HELP, tetris_start, tetris_update, tetris_resume, tetris_score, HI_TETRIS, true };
