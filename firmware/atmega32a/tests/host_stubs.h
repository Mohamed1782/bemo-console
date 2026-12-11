/* Fake lower layers so the GAME LOGIC can run on a PC. The display stub also CHECKS every draw:
 * windows must stay on the screen and every window must receive exactly w*h pixels. */
#define __AVR_ATmega32__ 1
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include "board.h"
#include "sound.h"
#include "ui.h"
#define CHECK(c, msg) do{ if(!(c)){ printf("FAIL: %s\n", msg); exit(1); } }while(0)

static uint32_t fake_now; static int8_t script[8]; static int sn, si;
uint32_t now(void){ return fake_now; }
int8_t input_dir(void){ return (si < sn) ? script[si++] : -1; }
void input_flush(void){ si = sn; }
uint16_t rnd(void){ return (uint16_t)rand(); }
uint16_t ui_rainbow(uint16_t i){ static const uint16_t c[8]={0xFD20,0xFFE0,0x87E0,0x07E0,0x07FF,0x041F,0x901F,0xF81F}; return c[i&7]; }
void sound_sfx(sfx_t s){ (void)s; }
uint16_t store_hi(uint8_t s){ (void)s; return 0; }
void ui_panel_draw(uint16_t a,uint16_t b){(void)a;(void)b;} void ui_panel_nums(uint16_t a,uint16_t b){(void)a;(void)b;}

static long win_expected, win_got; static bool win_open;
static void window_check(int x,int y,int w,int h){
    CHECK(x>=0 && y>=0 && w>0 && h>0, "window has bad origin/size");
    CHECK(x+w<=TFT_W && y+h<=TFT_H, "window leaves the screen");
}
void tft_begin(uint16_t x,uint16_t y,uint16_t w,uint16_t h){ window_check((int16_t)x,(int16_t)y,w,h); CHECK(!win_open,"window opened twice"); win_open=true; win_expected=(long)w*h; win_got=0; }
void tft_push(uint16_t c,uint16_t n){ (void)c; CHECK(win_open,"push outside window"); win_got+=n; }
void tft_end(void){ CHECK(win_open,"end without begin"); CHECK(win_got==win_expected,"window got wrong number of pixels"); win_open=false; }
void tft_fill(uint16_t x,uint16_t y,uint16_t w,uint16_t h,uint16_t c){ (void)c; window_check((int16_t)x,(int16_t)y,w,h); }
void tft_text_P(uint16_t x,uint16_t y,const char*p,uint8_t s,uint16_t f,uint16_t g){(void)x;(void)y;(void)p;(void)s;(void)f;(void)g;}
void tft_number(uint16_t x,uint16_t y,uint16_t v,uint8_t d,uint8_t s,uint16_t f,uint16_t g){(void)x;(void)y;(void)v;(void)d;(void)s;(void)f;(void)g;}
