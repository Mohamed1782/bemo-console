/* board.h - THE ONLY FILE THAT KNOWS THE WIRING.   *** ARDUINO NANO (ATmega328P) PORT ***
 * Chip (ATmega328P), pin map, display profile,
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

#if !defined(__AVR_ATmega328P__)
  #error "this is the Arduino Nano (ATmega328P) port - select Tools > Board > Arduino Nano"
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
#define BASS_ON           0              /* the Nano build has one buzzer (keep 0) */

/* ======================= pin map (Arduino Nano) =======================
 *   TFT  SCK=D13  MOSI=D11  CS=D10  DC=D8  RST=D7  BL=D5(OC0B)        (hardware SPI)
 *   D-pad  A0 A1 A2 A3  -> to GND         Blue 1 = D2 (INT0)   Blue 2 = D3 (INT1)
 *   Buzzer 1 = D9 (OC1A, Timer1)          Buzzer 2 not used on the Nano (BASS_ON = 0)
 *   The Arduino core owns Timer0 (millis): the 976 Hz tick is its COMPA interrupt, the backlight PWM is OC0B. */
  #define CS_PORT PORTB            /* D10 = PB2 */
  #define CS_BIT  PB2
  #define DC_PORT PORTB            /* D8  = PB0 */
  #define DC_BIT  PB0
  #define RST_PORT PORTD           /* D7  = PD7 */
  #define RST_BIT PD7
  #define BL_PORT PORTD            /* D5  = PD5 = OC0B */
  #define BL_BIT  PD5
  #define BL_OCR  OCR0B
  #define BL_TCCR TCCR0A
  #define BL_COM_BIT COM0B1
  #define BUZ1_PORT PORTB          /* D9 = PB1 = OC1A */
  #define BUZ1_BIT  PB1
  #define DPAD_READ() ((uint8_t)(~PINC) & 0x0F)             /* A0..A3 = PC0..PC3, pressed = 1 */
  #define B1_PIN PIND              /* D2 = INT0 */
  #define B1_BIT PD2
  #define B2_PIN PIND              /* D3 = INT1 */
  #define B2_BIT PD3
  #define T0_IRQ_ON()  (TIMSK0 |=  (1<<OCIE0A))
  #define T0_IRQ_OFF() (TIMSK0 &= ~(1<<OCIE0A))
  #define INT0_DISABLE() (EIMSK &= ~(1<<INT0))

#define CS_LOW()   (CS_PORT &= ~(1<<CS_BIT))
#define CS_HIGH()  (CS_PORT |=  (1<<CS_BIT))
#define DC_CMD()   (DC_PORT &= ~(1<<DC_BIT))
#define DC_DATA()  (DC_PORT |=  (1<<DC_BIT))

void board_init(void);                   /* directions + pull-ups of every pin */
#endif
