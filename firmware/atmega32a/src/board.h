/* board.h - THE ONLY FILE THAT KNOWS THE WIRING.
 * Chip (ATmega32A), pin map, display profile,
 * timing constants. Every other file uses the names defined here.                              */
#ifndef BOARD_H
#define BOARD_H
#ifndef F_CPU
#define F_CPU 16000000UL
#endif
#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/pgmspace.h>
#include <avr/eeprom.h>
#include <avr/sleep.h>
#include <util/delay.h>
#include <util/atomic.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#define UNUSED __attribute__((unused))

#if !defined(__AVR_ATmega32__) && !defined(__AVR_ATmega32A__)
  #error "this project targets the ATmega32A (build with -mmcu=atmega32)"
#endif

/* ---------- display profile: 1 = 128x160   2 = 172x320 (1.47" ST7789V3)   3 = 240x240 ---------- */
#ifndef DISPLAY_PROFILE
#define DISPLAY_PROFILE 2
#endif
#if DISPLAY_PROFILE == 1
  #define TFT_W 128
  #define TFT_H 160
  #define TFT_XOFF 0
  #define TFT_YOFF 0
#elif DISPLAY_PROFILE == 2
  #define TFT_W 172
  #define TFT_H 320
  #define TFT_XOFF 34
  #define TFT_YOFF 0
#else
  #define TFT_W 240
  #define TFT_H 240
  #define TFT_XOFF 0
  #define TFT_YOFF 0
#endif
typedef char tft_area_must_be_under_65536[((uint32_t)TFT_W * TFT_H < 65536UL) ? 1 : -1];

/* ---------- SPI to the display (proven-clean on this board: mode 0, clk/16 = 1 MHz) ---------- */
#define TFT_INVERT    1
#define SPI_MODE_BITS 0                  /* 0 = mode 0, ((1<<CPOL)|(1<<CPHA)) = mode 3 */
#define SPI_DIV       16                 /* 2,4,8,16,32,64,128 */

/* ---------- timing (Timer0 overflow = system tick) ---------- */
#define TICKS_PER_S       976UL          /* 16 MHz / (64 * 256) */
#define IDLE_DIM_TICKS    (120UL * TICKS_PER_S)    /* 2 min  -> backlight dims   */
#define IDLE_SLEEP_TICKS  (300UL * TICKS_PER_S)    /* 5 min  -> power-down sleep */
#define REFRESH_TICKS     (4UL   * TICKS_PER_S)    /* display config re-sent every 4 s (self-heal) */
#define BL_DIM            25             /* PWM duty (0-255) of the dimmed backlight */
#define BASS_ON           0              /* 1 = second buzzer plays the bass line */

/* ======================= pin map ======================= */
  #define CS_PORT PORTB            /* PB4 */
  #define CS_BIT  PB4
  #define DC_PORT PORTB            /* PB1 */
  #define DC_BIT  PB1
  #define RST_PORT PORTB           /* PB0 */
  #define RST_BIT PB0
  #define BL_PORT PORTB            /* PB3 = OC0 */
  #define BL_BIT  PB3
  #define BL_OCR  OCR0
  #define BL_TCCR TCCR0
  #define BL_COM_BIT COM01
  #define BUZ1_PORT PORTD          /* PD5 = OC1A */
  #define BUZ1_BIT  PD5
  #define BUZ2_PORT PORTD          /* PD7 = OC2  */
  #define BUZ2_BIT  PD7
  #define DPAD_READ() ((uint8_t)((~PINA) >> 1) & 0x0F)      /* PA1..PA4 (PA0 is broken), pressed = 1 */
  #define B1_PIN PIND              /* PD2 = INT0 */
  #define B1_BIT PD2
  #define B2_PIN PIND              /* PD3 = INT1 */
  #define B2_BIT PD3
  #define T0_START() (TCCR0=(1<<WGM00)|(1<<WGM01)|(1<<COM01)|(1<<CS01)|(1<<CS00))
  #define T0_STOP()  (TCCR0=0)
  #define T0_IRQ_ON()  (TIMSK |=  (1<<TOIE0))
  #define T0_IRQ_OFF() (TIMSK &= ~(1<<TOIE0))
  #define INT0_DISABLE() (GICR &= ~(1<<INT0))

#define CS_LOW()   (CS_PORT &= ~(1<<CS_BIT))
#define CS_HIGH()  (CS_PORT |=  (1<<CS_BIT))
#define DC_CMD()   (DC_PORT &= ~(1<<DC_BIT))
#define DC_DATA()  (DC_PORT |=  (1<<DC_BIT))

void board_init(void);                   /* directions + pull-ups of every pin */
#endif
