/* tft.h - DISPLAY DRIVER (SPI + ST7789) and text/number drawing. No game knowledge in here. */
#ifndef TFT_DRIVER_H
#define TFT_DRIVER_H
#include "board.h"

#define C_WHITE   0xFFFF
#define C_YELLOW  0xFFE0
#define C_CYAN    0x07FF
#define C_RED     0xF800
#define C_ORANGE  0xFD20
#define C_GREY    0x7BEF
#define C_GREEN   0x07E0
#define C_NAVY    0x0004
#define C_PANEL   0x0012
#define C_BG_A    0x0846
#define C_BG_B    0x10A9

void tft_init(void);       /* SPI hardware + panel reset + configuration */
void tft_refresh(void);    /* re-send configuration (self-heal)          */
void tft_sleep(void);      /* display off + sleep-in                      */

void tft_fill(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void tft_box (uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t border, uint16_t fill);

/* streaming: open a window, push pixels (colour x count), close */
void tft_begin(uint16_t x, uint16_t y, uint16_t w, uint16_t h);
void tft_push(uint16_t color, uint16_t count);
void tft_end(void);

void tft_char(uint16_t x, uint16_t y, char ch, uint8_t scale, uint16_t fg, uint16_t bg);
void tft_text_P(uint16_t x, uint16_t y, const char *p, uint8_t scale, uint16_t fg, uint16_t bg);
void tft_text_center_P(uint16_t y, const char *p, uint8_t scale, uint16_t fg, uint16_t bg);
void tft_number(uint16_t x, uint16_t y, uint16_t v, uint8_t digits, uint8_t scale, uint16_t fg, uint16_t bg);

#define TXT(x,y,str,s,fg,bg) tft_text_P((x),(y),PSTR(str),(s),(fg),(bg))
#define TXTC(y,str,s,fg,bg)  tft_text_center_P((y),PSTR(str),(s),(fg),(bg))
#endif
