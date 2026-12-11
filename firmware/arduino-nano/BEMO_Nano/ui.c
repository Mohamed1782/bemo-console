#include "ui.h"
#include "tft.h"
#include "input.h"
#include "power.h"
#include "store.h"
#include "timebase.h"

/* ---------------- random numbers ---------------- */
static uint16_t rng = 0xACE1;
uint16_t rnd(void){ rng ^= rng << 7; rng ^= rng >> 9; rng ^= rng << 8; return rng; }
void rnd_stir(void){ rng ^= (uint16_t)now() ^ TCNT1; if(!rng) rng = 0xACE1; }   /* human timing = seed */

static const uint16_t RAINBOW[8] PROGMEM = {
    0xFD20, 0xFFE0, 0x87E0, 0x07E0, 0x07FF, 0x041F, 0x901F, 0xF81F
};
uint16_t ui_rainbow(uint16_t i){ return pgm_read_word(&RAINBOW[i & 7]); }

/* ---------------- top bar ---------------- */
#define PAD  10                    /* HI / SC text starts this many pixels inside the screen edge */
#define HI_X (3 + PAD)             /* "HI" label;  its number starts 14 px later */
#define SC_X (TFT_W - 41 - PAD)    /* "SC" label;  its number starts 14 px later */
void ui_panel_nums(uint16_t hi, uint16_t score){
    tft_number(HI_X + 14,  4, (score > hi) ? score : hi, 4, 1, C_YELLOW, C_PANEL);
    tft_number(SC_X + 14, 4, score,                     4, 1, C_CYAN,   C_PANEL);
}
void ui_panel_draw(uint16_t hi, uint16_t score){
    tft_fill(0, 0, TFT_W, PANEL_H - 1, C_PANEL);
    tft_fill(0, PANEL_H - 1, TFT_W, 1, C_CYAN);
    TXT(HI_X, 4, "HI", 1, C_ORANGE, C_PANEL);
    TXT(SC_X, 4, "SC", 1, C_ORANGE, C_PANEL);
    ui_panel_nums(hi, score);
}

/* ---------------- overlays ---------------- */
#define GO_Y ((TFT_H - 62) / 2)
void ui_pause(void){
    tft_box((TFT_W - 80) / 2, (TFT_H - 28) / 2, 80, 28, C_CYAN, C_NAVY);
    TXTC((TFT_H - 28) / 2 + 7, "PAUSED", 2, C_YELLOW, C_NAVY);
}
void ui_game_over(uint16_t score, bool new_hi){
    tft_box(8, GO_Y, TFT_W - 16, 62, C_RED, C_NAVY);
    TXTC(GO_Y + 6, "GAME OVER", 2, C_YELLOW, C_NAVY);
    TXT((TFT_W - 60) / 2, GO_Y + 28, "SCORE", 1, C_WHITE, C_NAVY);
    tft_number((TFT_W - 60) / 2 + 36, GO_Y + 28, score, 4, 1, C_CYAN, C_NAVY);
    if(new_hi) TXTC(GO_Y + 42, "NEW HIGH SCORE!", 1, C_ORANGE, C_NAVY);
}
void ui_game_over_hint(void){ TXTC(GO_Y + 48, "B1 AGAIN B2 MENU", 1, C_GREY, C_NAVY); }

/* ---------------- arrow setup ---------------- */
#define CAL_S ((TFT_W >= 150) ? 2 : 1)

static void key_box(uint8_t i, bool down){            /* live state of one physical key */
    static const char L[6] = {'0','1','2','3','A','B'};
    uint16_t bw = TFT_W / 6 - 4, x = 2 + i * (TFT_W / 6), y = MY(130);
    uint16_t bg = down ? C_GREEN : 0x8000;
    tft_fill(x, y, bw, 22, bg);
    tft_char(x + (bw - 6) / 2, y + 7, L[i], 1, down ? 0x0000 : C_WHITE, bg);
}
static void keys_update(uint8_t keys, uint8_t *prev, bool force){
    uint8_t ch = force ? 0x3F : (keys ^ *prev);
    for(uint8_t i = 0; i < 6; i++) if(ch & (1 << i)) key_box(i, keys & (1 << i));
    *prev = keys;
}

/* waits for ONE stable pad press; keys already stuck low are ignored; gives up at 'deadline' (0xFF) */
static uint8_t wait_press(uint32_t deadline, uint8_t *shown){
    uint8_t stuck = input_raw() & 0x0F;
    for(;;){
        power_activity();
        keys_update(input_raw(), shown, false);
        stuck &= input_raw();
        uint8_t k = input_raw() & 0x0F & ~stuck;
        if(k && !(k & (k - 1))){                                         /* exactly one new key */
            uint8_t stable = 0;
            while(stable < 6 && (input_raw() & 0x0F & ~stuck) == k){ _delay_ms(5); stable++; }
            if(stable >= 6){
                uint8_t b = 0; while(!((k >> b) & 1)) b++;
                for(uint16_t t = 0; t < 300 && (input_raw() & (1 << b)); t++) _delay_ms(5);   /* wait release */
                _delay_ms(40);
                return b;
            }
        }
        if((int32_t)(now() - deadline) >= 0) return 0xFF;
        _delay_ms(2);
    }
}

void ui_calibrate(void){
    tft_fill(0, 0, TFT_W, TFT_H, C_NAVY);
    TXTC(MY(14), "ARROW SETUP", CAL_S, C_YELLOW, C_NAVY);
    TXTC(MY(36), "HOLD DEVICE UPRIGHT", 1, C_GREY, C_NAVY);
    TXTC(MY(46), "UP = TOP OF THE SCREEN", 1, C_GREY, C_NAVY);
    TXTC(MY(122), "LIVE KEYS (0-3 PAD, A B BLUE)", 1, C_GREY, C_NAVY);
    uint8_t shown = 0; keys_update(input_raw(), &shown, true);

    uint8_t map[4], used = 0;
    for(uint8_t d = 0; d < 4; d++){
        tft_fill(0, MY(70), TFT_W, 7 * CAL_S + 2, C_NAVY);
        switch(d){
        case 0:  TXTC(MY(70), "PRESS UP",    CAL_S, C_CYAN, C_NAVY); break;
        case 1:  TXTC(MY(70), "PRESS DOWN",  CAL_S, C_CYAN, C_NAVY); break;
        case 2:  TXTC(MY(70), "PRESS LEFT",  CAL_S, C_CYAN, C_NAVY); break;
        default: TXTC(MY(70), "PRESS RIGHT", CAL_S, C_CYAN, C_NAVY); break;
        }
        uint8_t b;
        for(;;){
            b = wait_press(now() + 20UL * TICKS_PER_S, &shown);
            if(b == 0xFF){                                               /* nothing for 20 s: keep going */
                tft_fill(0, MY(70), TFT_W, 7 * CAL_S + 2, C_NAVY);
                TXTC(MY(70), "NO INPUT - DEFAULT", 1, C_ORANGE, C_NAVY);
                _delay_ms(1500);
                input_flush();
                return;
            }
            if(!(used & (1 << b))) break;                                /* ignore a key already used */
        }
        used |= 1 << b;
        map[b] = d;
        tft_fill((TFT_W - 4 * 24) / 2 + d * 24, MY(100), 20, 14, C_GREEN);   /* progress */
    }
    input_set_map(map);
    store_map_save(map);
    tft_fill(0, MY(70), TFT_W, 7 * CAL_S + 2, C_NAVY);
    TXTC(MY(70), "SAVED", CAL_S, C_GREEN, C_NAVY);
    _delay_ms(900);
    input_flush();
}
