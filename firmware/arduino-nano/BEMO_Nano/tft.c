#include "tft.h"

/* ---------------- SPI ---------------- */
static void spi_init(void){
#if SPI_DIV == 2
    SPCR = (1<<SPE)|(1<<MSTR)|SPI_MODE_BITS;                     SPSR = (1<<SPI2X);
#elif SPI_DIV == 4
    SPCR = (1<<SPE)|(1<<MSTR)|SPI_MODE_BITS;                     SPSR = 0;
#elif SPI_DIV == 8
    SPCR = (1<<SPE)|(1<<MSTR)|SPI_MODE_BITS|(1<<SPR0);           SPSR = (1<<SPI2X);
#elif SPI_DIV == 16
    SPCR = (1<<SPE)|(1<<MSTR)|SPI_MODE_BITS|(1<<SPR0);           SPSR = 0;
#elif SPI_DIV == 32
    SPCR = (1<<SPE)|(1<<MSTR)|SPI_MODE_BITS|(1<<SPR1);           SPSR = (1<<SPI2X);
#elif SPI_DIV == 64
    SPCR = (1<<SPE)|(1<<MSTR)|SPI_MODE_BITS|(1<<SPR1);           SPSR = 0;
#else
    SPCR = (1<<SPE)|(1<<MSTR)|SPI_MODE_BITS|(1<<SPR1)|(1<<SPR0); SPSR = 0;
#endif
}
static inline void spi_tx(uint8_t b){ SPDR = b; while(!(SPSR & (1<<SPIF))); }

/* ---------------- ST7789 commands ---------------- */
static void cmd(uint8_t c){ DC_CMD(); CS_LOW(); spi_tx(c); CS_HIGH(); }
static void data8(uint8_t d){ DC_DATA(); CS_LOW(); spi_tx(d); CS_HIGH(); }

static void window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1){
    uint16_t xa = x0 + TFT_XOFF, xb = x1 + TFT_XOFF;
    uint16_t ya = y0 + TFT_YOFF, yb = y1 + TFT_YOFF;
    cmd(0x2A); DC_DATA(); CS_LOW();                  /* column address */
    spi_tx(xa>>8); spi_tx(xa); spi_tx(xb>>8); spi_tx(xb); CS_HIGH();
    cmd(0x2B); DC_DATA(); CS_LOW();                  /* row address    */
    spi_tx(ya>>8); spi_tx(ya); spi_tx(yb>>8); spi_tx(yb); CS_HIGH();
    cmd(0x2C);                                       /* memory write   */
}

static void configure(void){
    cmd(0x3A); data8(0x55);                          /* 16-bit colour */
    cmd(0x36); data8(0x00);                          /* portrait, RGB */
#if TFT_INVERT
    cmd(0x21);
#endif
    cmd(0x13);                                       /* normal mode   */
}

void tft_init(void){
    spi_init();
    CS_HIGH();
    RST_PORT |=  (1<<RST_BIT); _delay_ms(10);
    RST_PORT &= ~(1<<RST_BIT); _delay_ms(20);
    RST_PORT |=  (1<<RST_BIT); _delay_ms(120);
    cmd(0x01); _delay_ms(150);                       /* software reset */
    cmd(0x11); _delay_ms(120);                       /* sleep out      */
    configure();
    cmd(0x29); _delay_ms(20);                        /* display on     */
}
void tft_refresh(void){ configure(); cmd(0x29); }
void tft_sleep(void){ cmd(0x28); cmd(0x10); }

/* ---------------- streaming + rectangles ---------------- */
void tft_begin(uint16_t x, uint16_t y, uint16_t w, uint16_t h){
    window(x, y, x + w - 1, y + h - 1);
    DC_DATA(); CS_LOW();
}
void tft_push(uint16_t color, uint16_t n){
    uint8_t hi = color >> 8, lo = color;
    if(!n) return;
    SPDR = hi;
    while(--n){
        while(!(SPSR & (1<<SPIF)));
        SPDR = lo;
        while(!(SPSR & (1<<SPIF)));
        SPDR = hi;
    }
    while(!(SPSR & (1<<SPIF)));
    SPDR = lo;
    while(!(SPSR & (1<<SPIF)));
}
void tft_end(void){ CS_HIGH(); }

void tft_fill(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color){
    tft_begin(x, y, w, h);
    tft_push(color, w * h);
    tft_end();
}
void tft_box(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t border, uint16_t fill){
    tft_fill(x, y, w, h, border);
    tft_fill(x + 2, y + 2, w - 4, h - 4, fill);
}

/* ---------------- 5x7 font, ASCII 32..90 (upper case only) ---------------- */
static const uint8_t FONT[] PROGMEM = {
    0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x5F,0x00,0x00, 0x00,0x07,0x00,0x07,0x00, 0x14,0x7F,0x14,0x7F,0x14,
    0x24,0x2A,0x7F,0x2A,0x12, 0x23,0x13,0x08,0x64,0x62, 0x36,0x49,0x56,0x20,0x50, 0x00,0x08,0x07,0x03,0x00,
    0x00,0x1C,0x22,0x41,0x00, 0x00,0x41,0x22,0x1C,0x00, 0x2A,0x1C,0x7F,0x1C,0x2A, 0x08,0x08,0x3E,0x08,0x08,
    0x00,0x80,0x70,0x30,0x00, 0x08,0x08,0x08,0x08,0x08, 0x00,0x00,0x60,0x60,0x00, 0x20,0x10,0x08,0x04,0x02,
    0x3E,0x51,0x49,0x45,0x3E, 0x00,0x42,0x7F,0x40,0x00, 0x72,0x49,0x49,0x49,0x46, 0x21,0x41,0x49,0x4D,0x33,
    0x18,0x14,0x12,0x7F,0x10, 0x27,0x45,0x45,0x45,0x39, 0x3C,0x4A,0x49,0x49,0x31, 0x41,0x21,0x11,0x09,0x07,
    0x36,0x49,0x49,0x49,0x36, 0x46,0x49,0x49,0x29,0x1E, 0x00,0x00,0x14,0x00,0x00, 0x00,0x40,0x34,0x00,0x00,
    0x00,0x08,0x14,0x22,0x41, 0x14,0x14,0x14,0x14,0x14, 0x00,0x41,0x22,0x14,0x08, 0x02,0x01,0x59,0x09,0x06,
    0x3E,0x41,0x5D,0x59,0x4E, 0x7C,0x12,0x11,0x12,0x7C, 0x7F,0x49,0x49,0x49,0x36, 0x3E,0x41,0x41,0x41,0x22,
    0x7F,0x41,0x41,0x41,0x3E, 0x7F,0x49,0x49,0x49,0x41, 0x7F,0x09,0x09,0x09,0x01, 0x3E,0x41,0x41,0x51,0x73,
    0x7F,0x08,0x08,0x08,0x7F, 0x00,0x41,0x7F,0x41,0x00, 0x20,0x40,0x41,0x3F,0x01, 0x7F,0x08,0x14,0x22,0x41,
    0x7F,0x40,0x40,0x40,0x40, 0x7F,0x02,0x1C,0x02,0x7F, 0x7F,0x04,0x08,0x10,0x7F, 0x3E,0x41,0x41,0x41,0x3E,
    0x7F,0x09,0x09,0x09,0x06, 0x3E,0x41,0x51,0x21,0x5E, 0x7F,0x09,0x19,0x29,0x46, 0x26,0x49,0x49,0x49,0x32,
    0x03,0x01,0x7F,0x01,0x03, 0x3F,0x40,0x40,0x40,0x3F, 0x1F,0x20,0x40,0x20,0x1F, 0x3F,0x40,0x38,0x40,0x3F,
    0x63,0x14,0x08,0x14,0x63, 0x03,0x04,0x78,0x04,0x03, 0x61,0x59,0x49,0x4D,0x43
};

void tft_char(uint16_t x, uint16_t y, char ch, uint8_t s, uint16_t fg, uint16_t bg){
    if(ch < 32 || ch > 90) ch = 32;
    uint8_t cols[5];
    for(uint8_t i = 0; i < 5; i++) cols[i] = pgm_read_byte(&FONT[(ch - 32) * 5 + i]);
    tft_begin(x, y, 6 * s, 7 * s);
    for(uint8_t ry = 0; ry < 7; ry++)
        for(uint8_t sy = 0; sy < s; sy++)
            for(uint8_t cx = 0; cx < 6; cx++)
                tft_push((cx < 5 && ((cols[cx] >> ry) & 1)) ? fg : bg, s);
    tft_end();
}
void tft_text_P(uint16_t x, uint16_t y, const char *p, uint8_t s, uint16_t fg, uint16_t bg){
    char c;
    while((c = pgm_read_byte(p++))){ tft_char(x, y, c, s, fg, bg); x += 6 * s; }
}
void tft_text_center_P(uint16_t y, const char *p, uint8_t s, uint16_t fg, uint16_t bg){
    tft_text_P((uint16_t)((TFT_W - (int16_t)strlen_P(p) * 6 * s) / 2), y, p, s, fg, bg);
}
void tft_number(uint16_t x, uint16_t y, uint16_t v, uint8_t digits, uint8_t s, uint16_t fg, uint16_t bg){
    uint16_t max = 1;
    for(uint8_t i = 0; i < digits; i++) max *= 10;           /* digits <= 4 */
    if(v >= max) v = max - 1;
    for(int8_t i = digits - 1; i >= 0; i--){
        tft_char(x + i * 6 * s, y, '0' + v % 10, s, fg, bg);
        v /= 10;
    }
}
