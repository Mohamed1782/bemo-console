/* invaders.c - SPACE INVADERS.  Pure game logic + drawing through tft.h.  No registers in this file.
 * Controls: LEFT/RIGHT move the ship, UP (or DOWN) fire.  (Blue 1 pause, Blue 2 menu: main.c) */
#include "game.h"
#include "tft.h"
#include "ui.h"
#include "input.h"
#include "sound.h"
#include "store.h"
#include "timebase.h"

#define ACOLS  5                                  /* 5 x 3 aliens */
#define AROWS  3
#define APX    ((TFT_W >= 160) ? 28 : 22)         /* horizontal / vertical distance between aliens */
#define APY    22
#define SPR    16                                 /* sprite size on screen: 8 art pixels x 2 */
#define STEPX  4                                  /* formation moves 4 px per step, drops 8 px at the edge */
#define DROP   8
#define PSTEP  8                                  /* ship moves 8 px per key event */
#define BAR_Y  (TFT_H - 16)                       /* bottom bar (lives, wave) */
#define PLY    (BAR_Y - 12 - 6)                   /* ship top y */
#define PMIN   8
#define PMAX   (TFT_W - 24)

/* 8x8 alien art, 2 animation frames each, one byte per row (bit 7 = left pixel) */
static const uint8_t ALIEN[AROWS][2][8] PROGMEM = {
    {{0x18,0x3C,0x7E,0xDB,0xFF,0x24,0x5A,0xA5}, {0x18,0x3C,0x7E,0xDB,0xFF,0x5A,0x81,0x42}},
    {{0x24,0xA5,0xFF,0xDB,0xFF,0x7E,0x24,0x42}, {0x24,0x24,0x7E,0xDB,0xFF,0xBD,0xA5,0x18}},
    {{0x3C,0x7E,0xFF,0xE7,0xFF,0x3C,0x66,0xC3}, {0x3C,0x7E,0xFF,0xE7,0xFF,0x3C,0x66,0x33}},
};
static const uint8_t SHIP[6] PROGMEM = { 0x18, 0x18, 0x3C, 0x7E, 0xFF, 0xFF };
static const uint8_t POINTS[AROWS] PROGMEM = { 30, 20, 10 };

typedef struct { int16_t x, y; bool on; } bullet_t;

static uint8_t  alive[AROWS];                     /* bit c of alive[r] = alien in column c, row r is alive */
static int16_t  fx, fy;                           /* position of the formation (top-left alien)            */
static int8_t   fdir;                             /* +1 right, -1 left */
static uint8_t  frame;                            /* animation frame */
static int16_t  px;                               /* ship x */
static bullet_t pb, ab[3];                        /* player bullet, alien bullets */
static uint8_t  lives, wave;
static uint16_t score;
static bool     dead, flash;
static uint32_t t_pb, t_ab, t_fire, t_form, t_flash, t_inv;

/* ---------------- drawing helpers ---------------- */
static inline uint16_t bg_at(int16_t x, int16_t y){            /* same chequered floor as snake / tetris */
    return ((((uint16_t)x >> 3) ^ (((uint16_t)y - PANEL_H) >> 3)) & 1) ? C_BG_A : C_BG_B;
}
static uint16_t row_color(uint8_t r){ return ui_rainbow(r == 0 ? 7 : (r == 1 ? 4 : 2)); }

/* draw a w x h block: sprite (2x scaled, colour col) on top of the floor (or a flat colour).
 * The block is bigger than the sprite, so drawing it at a new place also erases the old one. */
static void blit(int16_t x0, int16_t y0, uint8_t w, uint8_t h, const uint8_t *spr,
                 int16_t sx, int16_t sy, uint8_t rows, uint16_t col, uint16_t flat){
    tft_begin(x0, y0, w, h);
    for(uint8_t j = 0; j < h; j++){
        int16_t py = y0 + j, r = py - sy;
        uint8_t bits = 0;
        if(spr && r >= 0 && (r >> 1) < rows) bits = pgm_read_byte(&spr[r >> 1]);
        uint16_t run = 0, rc = 0;
        for(uint8_t i = 0; i < w; i++){
            int16_t qx = x0 + i, cx = qx - sx;
            uint16_t c = (bits && cx >= 0 && (cx >> 1) < 8 && (bits & (0x80 >> (cx >> 1)))) ? col
                       : (flat ? flat : bg_at(qx, py));
            if(run && c == rc) run++;
            else { if(run) tft_push(rc, run); rc = c; run = 1; }
        }
        if(run) tft_push(rc, run);
    }
    tft_end();
}
static void floor_rect(int16_t x, int16_t y, uint8_t w, uint8_t h){ blit(x, y, w, h, 0, 0, 0, 0, 0, 0); }

static inline int16_t ax(uint8_t c){ return fx + c * APX; }
static inline int16_t ay(uint8_t r){ return fy + r * APY; }

static void draw_alien(uint8_t c, uint8_t r, uint8_t top_margin){
    blit(ax(c) - 4, ay(r) - top_margin, SPR + 8, SPR + top_margin,
         &ALIEN[r][frame][0], ax(c), ay(r), 8, row_color(r), 0);
}
static void draw_formation(uint8_t top_margin){
    for(uint8_t r = 0; r < AROWS; r++)
        for(uint8_t c = 0; c < ACOLS; c++) if(alive[r] & (1 << c)) draw_alien(c, r, top_margin);
}
static void draw_player(uint16_t col){ blit(px - 8, PLY, SPR + 16, 12, SHIP, px, PLY, 6, col, 0); }
static void draw_bullet(const bullet_t *b, uint16_t col){ tft_fill(b->x, b->y, 2, 8, col); }
static void draw_bullets(void){
    if(pb.on) draw_bullet(&pb, C_YELLOW);
    for(uint8_t i = 0; i < 3; i++) if(ab[i].on) draw_bullet(&ab[i], C_ORANGE);
}

static void draw_bar(void){
    tft_fill(0, BAR_Y, TFT_W, 16, C_PANEL);
    tft_fill(0, BAR_Y, TFT_W, 1, C_CYAN);
    for(uint8_t i = 0; i < lives; i++)
        blit(4 + i * 20, BAR_Y + 2, 16, 12, SHIP, 4 + i * 20, BAR_Y + 2, 6, C_WHITE, C_PANEL);
    TXT(TFT_W - 66, BAR_Y + 5, "WAVE", 1, C_ORANGE, C_PANEL);
    tft_number(TFT_W - 36, BAR_Y + 5, wave + 1, 2, 1, C_CYAN, C_PANEL);
}
static void draw_floor(void){                                       /* whole play area, streamed row by row */
    tft_begin(0, PANEL_H, TFT_W, BAR_Y - PANEL_H);
    for(uint16_t y = PANEL_H; y < BAR_Y; y++)
        for(uint16_t x = 0; x < TFT_W; x += 8){
            uint16_t w = TFT_W - x; if(w > 8) w = 8;
            tft_push(bg_at(x, y), w);
        }
    tft_end();
}
static void draw_all(void){
    ui_panel_draw(store_hi(HI_INVADERS), score);
    draw_floor();
    draw_bar();
    draw_formation(0);
    draw_player(flash ? C_RED : C_WHITE);
    draw_bullets();
}

/* ---------------- rules ---------------- */
static uint8_t alive_count(void){
    uint8_t n = 0;
    for(uint8_t r = 0; r < AROWS; r++) for(uint8_t c = 0; c < ACOLS; c++) if(alive[r] & (1 << c)) n++;
    return n;
}
static uint32_t form_ticks(void){                                  /* fewer aliens = faster */
    int16_t base = 520 - wave * 45; if(base < 200) base = 200;
    return 40 + (uint32_t)(base - 40) * alive_count() / (ACOLS * AROWS);
}
static bool overlap(int16_t x1, int16_t y1, int16_t w1, int16_t h1, int16_t x2, int16_t y2, int16_t w2, int16_t h2){
    return x1 < x2 + w2 && x2 < x1 + w1 && y1 < y2 + h2 && y2 < y1 + h1;
}

static void new_wave(void){
    for(uint8_t r = 0; r < AROWS; r++) alive[r] = (1 << ACOLS) - 1;
    fx = (TFT_W - ((ACOLS - 1) * APX + SPR)) / 2;
    fy = PANEL_H + 20 + ((wave > 4) ? 4 : wave) * 8;               /* later waves start lower */
    fdir = 1; frame = 0;
    pb.on = false; for(uint8_t i = 0; i < 3; i++) ab[i].on = false;
    uint32_t t = now();
    t_form = t + form_ticks(); t_pb = t; t_ab = t + 30; t_fire = t + 900; t_inv = 0;
}

static void player_hit(void){
    sound_sfx(SFX_HIT);
    if(lives) lives--;
    for(uint8_t i = 0; i < 3; i++) if(ab[i].on){ floor_rect(ab[i].x, ab[i].y, 2, 8); ab[i].on = false; }
    if(!lives){ dead = true; return; }
    draw_bar();
    flash = true; t_flash = now() + 250; t_inv = now() + 1500;     /* red flash, then 1.5 s protection */
    draw_player(C_RED);
}

static void kill_alien(uint8_t r, uint8_t c){
    alive[r] &= ~(1 << c);
    floor_rect(ax(c), ay(r), SPR, SPR);
    score += pgm_read_byte(&POINTS[r]);
    sound_sfx(SFX_EAT);
    ui_panel_nums(store_hi(HI_INVADERS), score);
}

static void step_player_bullet(void){
    floor_rect(pb.x, pb.y, 2, 8);
    pb.y -= 8;
    if(pb.y < PANEL_H){ pb.on = false; return; }
    for(uint8_t r = 0; r < AROWS; r++)
        for(uint8_t c = 0; c < ACOLS; c++)
            if((alive[r] & (1 << c)) && overlap(pb.x, pb.y, 2, 8, ax(c), ay(r), SPR, SPR)){
                kill_alien(r, c); pb.on = false; return;
            }
    draw_bullet(&pb, C_YELLOW);
}

static void step_alien_bullets(void){
    for(uint8_t i = 0; i < 3; i++) if(ab[i].on){
        floor_rect(ab[i].x, ab[i].y, 2, 8);
        ab[i].y += 5;
        if(ab[i].y + 8 >= BAR_Y){ ab[i].on = false; continue; }
        if(now() >= t_inv && overlap(ab[i].x, ab[i].y, 2, 8, px, PLY, SPR, 12)){
            ab[i].on = false; player_hit(); if(dead) return; continue;
        }
        draw_bullet(&ab[i], C_ORANGE);
    }
}

static void alien_fire(void){
    for(uint8_t tries = 0; tries < 6; tries++){
        uint8_t c = rnd() % ACOLS;
        int8_t r = AROWS - 1;
        while(r >= 0 && !(alive[r] & (1 << c))) r--;                /* lowest alien of that column */
        if(r < 0) continue;
        for(uint8_t i = 0; i < 3; i++) if(!ab[i].on){
            ab[i].x = ax(c) + 7; ab[i].y = ay(r) + SPR; ab[i].on = true;
            draw_bullet(&ab[i], C_ORANGE);
            return;
        }
        return;
    }
}

static void formation_step(void){
    uint8_t any = 0;
    for(uint8_t r = 0; r < AROWS; r++) any |= alive[r];
    if(!any) return;
    uint8_t minc = 0, maxc = ACOLS - 1;
    while(!(any & (1 << minc))) minc++;
    while(!(any & (1 << maxc))) maxc--;
    int16_t left = ax(minc), right = ax(maxc) + SPR;
    uint8_t margin = 0;
    if((fdir > 0 && right + STEPX > TFT_W - 4) || (fdir < 0 && left - STEPX < 4)){
        fy += DROP; fdir = -fdir; margin = DROP;                    /* edge: go down and turn around */
    } else fx += fdir * STEPX;
    frame ^= 1;
    draw_formation(margin);
    draw_bullets();
    for(uint8_t r = 0; r < AROWS; r++)                              /* aliens reached the ship? */
        if((alive[r]) && ay(r) + SPR >= PLY - 2) dead = true;
}

static void move_player(int16_t dx){
    int16_t n = px + dx;
    if(n < PMIN) n = PMIN;
    if(n > PMAX) n = PMAX;
    if(n == px) return;
    px = n;
    draw_player(flash ? C_RED : C_WHITE);
}

static void fire(void){
    if(pb.on) return;
    pb.x = px + 7; pb.y = PLY - 8; pb.on = true;
    draw_bullet(&pb, C_YELLOW);
    sound_sfx(SFX_SHOT);
    t_pb = now() + 18;
}

/* ---------------- game interface ---------------- */
static void invaders_start(void){
    score = 0; lives = 3; wave = 0; dead = false; flash = false;
    px = (TFT_W - SPR) / 2;
    new_wave();
    input_flush();
    draw_all();
}

static bool invaders_update(void){
    int8_t d;
    while((d = input_dir()) >= 0){
        if(d == D_LEFT) move_player(-PSTEP);
        else if(d == D_RIGHT) move_player(PSTEP);
        else fire();
    }
    uint32_t t = now();
    if(flash && (int32_t)(t - t_flash) >= 0){ flash = false; draw_player(C_WHITE); }
    if(pb.on && (int32_t)(t - t_pb) >= 0){ t_pb = t + 18; step_player_bullet(); }
    if((int32_t)(t - t_ab) >= 0){ t_ab = t + 30; step_alien_bullets(); }
    if((int32_t)(t - t_fire) >= 0){ t_fire = t + 400 + rnd() % 700; alien_fire(); }
    if((int32_t)(t - t_form) >= 0){ t_form = t + form_ticks(); formation_step(); }
    if(!alive_count()){                                             /* wave cleared */
        wave++; sound_sfx(SFX_LINE);
        new_wave();
        draw_all();
    }
    return !dead;
}
static void invaders_resume(void){
    uint32_t t = now();
    t_form = t + form_ticks(); t_pb = t; t_ab = t + 30; t_fire = t + 600; t_flash = t + 250;
    draw_all();
}
static uint16_t invaders_score(void){ return score; }

static const char NAME[] PROGMEM = "INVADERS";
static const char HELP[] PROGMEM = "L/R MOVE  UP/DOWN FIRE";
const game_t GAME_INVADERS = { NAME, HELP, invaders_start, invaders_update, invaders_resume, invaders_score, HI_INVADERS, true };
