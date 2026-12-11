/* snake.c - SNAKE.  Pure game logic + drawing through tft.h.  No registers in this file. */
#include "game.h"
#include "tft.h"
#include "ui.h"
#include "input.h"
#include "sound.h"
#include "store.h"
#include "timebase.h"

#if DISPLAY_PROFILE == 1
  #define CELL 8
#elif DISPLAY_PROFILE == 2
  #define CELL 10
#else
  #define CELL 12
#endif
#define GW    (TFT_W / CELL)                    /* grid size in cells */
#define GH    ((TFT_H - PANEL_H) / CELL)
#define NCELL (GW * GH)
#define RING  (((NCELL) + 7) & ~7)              /* multiple of 8 -> the rainbow stays continuous */
#define FX0   ((TFT_W - GW * CELL) / 2)

static uint8_t  sx[RING], sy[RING];             /* body segments, ring buffer from tail to head */
static uint8_t  occ[(NCELL + 7) / 8];           /* 1 bit per cell: occupied by the snake?      */
static uint16_t s_head, s_tail, s_len;
static uint8_t  cur_dir, fx, fy;                /* heading, food position */
static uint16_t score, step_ticks;
static uint32_t t_next;                         /* time of the next step  */

static const int8_t DX[4] = {0, 0, -1, 1};
static const int8_t DY[4] = {-1, 1, 0, 0};

static inline bool occ_get(uint8_t x, uint8_t y){ uint16_t i = y * GW + x; return occ[i >> 3] &  (1 << (i & 7)); }
static inline void occ_set(uint8_t x, uint8_t y){ uint16_t i = y * GW + x; occ[i >> 3] |=  (1 << (i & 7)); }
static inline void occ_clr(uint8_t x, uint8_t y){ uint16_t i = y * GW + x; occ[i >> 3] &= ~(1 << (i & 7)); }

/* ---------------- drawing ---------------- */
static inline uint16_t cpx(uint8_t x){ return FX0 + (uint16_t)x * CELL; }
static inline uint16_t cpy(uint8_t y){ return PANEL_H + (uint16_t)y * CELL; }

static void cell_bg(uint8_t x, uint8_t y){
    tft_fill(cpx(x), cpy(y), CELL, CELL, ((x ^ y) & 1) ? C_BG_A : C_BG_B);
}
static void cell_item(uint8_t x, uint8_t y, uint16_t c){
    cell_bg(x, y);
    tft_fill(cpx(x) + 1, cpy(y) + 1, CELL - 2, CELL - 2, c);
}
static void field_redraw(void){
    tft_fill(0, PANEL_H, TFT_W, TFT_H - PANEL_H, C_NAVY);
    for(uint8_t y = 0; y < GH; y++){                      /* chequered background, one row of cells per window */
        tft_begin(FX0, cpy(y), GW * CELL, CELL);
        for(uint8_t ry = 0; ry < CELL; ry++)
            for(uint8_t x = 0; x < GW; x++)
                tft_push(((x ^ y) & 1) ? C_BG_A : C_BG_B, CELL);
        tft_end();
    }
    uint16_t i = s_tail;
    for(uint16_t k = 0; k < s_len; k++){
        cell_item(sx[i], sy[i], (i == s_head) ? C_WHITE : ui_rainbow(i));
        i = (i + 1) % RING;
    }
    cell_item(fx, fy, C_RED);
}

/* ---------------- game logic ---------------- */
static void food_pick(void){
    for(;;){
        uint8_t x = rnd() % GW, y = rnd() % GH;
        if(!occ_get(x, y)){ fx = x; fy = y; break; }
    }
}

static void snake_start(void){
    memset(occ, 0, sizeof occ);
    s_len = 4; s_tail = 0; s_head = 3;
    for(uint8_t i = 0; i < 4; i++){ sx[i] = GW / 2 - 3 + i; sy[i] = GH / 2; occ_set(sx[i], sy[i]); }
    cur_dir = D_RIGHT; score = 0; step_ticks = 215;
    input_flush();
    ui_panel_draw(store_hi(HI_SNAKE), 0);
    food_pick();
    field_redraw();
    t_next = now() + step_ticks;
}

static bool game_step(void){
    int8_t q;                                              /* take the first sensible direction from the queue */
    while((q = input_dir()) >= 0){
        if(q != cur_dir && q != (cur_dir ^ 1)){ cur_dir = q; break; }   /* not the same, not a U-turn */
    }
    int8_t nx = (int8_t)sx[s_head] + DX[cur_dir];
    int8_t ny = (int8_t)sy[s_head] + DY[cur_dir];
    if(nx < 0 || nx >= GW || ny < 0 || ny >= GH) return false;       /* hit the wall */

    bool eat = (nx == fx && ny == fy);
    uint8_t tx = sx[s_tail], ty = sy[s_tail];
    if(!eat) occ_clr(tx, ty);                                         /* the tail cell is free again */
    if(occ_get(nx, ny)) return false;                                 /* bit itself */

    if(!eat){ s_tail = (s_tail + 1) % RING; cell_bg(tx, ty); }
    cell_item(sx[s_head], sy[s_head], ui_rainbow(s_head));            /* old head becomes body */
    s_head = (s_head + 1) % RING;
    sx[s_head] = nx; sy[s_head] = ny; occ_set(nx, ny);
    cell_item(nx, ny, C_WHITE);                                       /* new head */

    if(eat){
        s_len++; score += 10; sound_sfx(SFX_EAT);
        if(step_ticks > 80) step_ticks -= 5;                          /* faster */
        ui_panel_nums(store_hi(HI_SNAKE), score);
        if(s_len >= NCELL) return false;                              /* board full */
        food_pick(); cell_item(fx, fy, C_RED);
    }
    return true;
}

static bool snake_update(void){
    if((int32_t)(now() - t_next) < 0) return true;                    /* not time yet */
    t_next += step_ticks;
    return game_step();
}
static void snake_resume(void){ field_redraw(); t_next = now() + step_ticks; }
static uint16_t snake_score(void){ return score; }

static const char NAME[] PROGMEM = "SNAKE";
static const char HELP[] PROGMEM = "ARROWS STEER THE SNAKE";
const game_t GAME_SNAKE = { NAME, HELP, snake_start, snake_update, snake_resume, snake_score, HI_SNAKE, false };
