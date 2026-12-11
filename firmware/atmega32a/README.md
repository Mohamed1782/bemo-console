# BEMO - handheld arcade (Snake, Tetris, Space Invaders) on ATmega32A

## Navigation
```
 BEMO menu  --Blue 1-->  game  --Blue 2-->  game menu  --Blue 2-->  BEMO menu
   |                       |                    |
   | UP/DOWN choose        | Blue 1 = pause     | Blue 1 = new game
   | Blue 2 = reset HI     |                    |
```

## Layers (each file only calls the layer below it)
```
 +----------------------------------------------------------------------+
 |  APPLICATION  main.c    BEMO menu, game menu, pause / game-over flow  |
 +----------------------------------------------------------------------+
 |  GAMES        snake.c  tetris.c  invaders.c      (game.h = contract)  |
 |               pure logic + drawing, NO registers                      |
 +----------------------------------------------------------------------+
 |  UI HELPERS   ui.c   top bar, overlays, arrow setup, random numbers   |
 +----------------------------------------------------------------------+
 |  DRIVERS      tft.c  input.c  sound.c  power.c  store.c  timebase.c   |
 +----------------------------------------------------------------------+
 |  BOARD        board.h / board.c   pins, display profile, constants    |
 +----------------------------------------------------------------------+
```
A game only uses `tft.h` (draw), `input.h` (buttons), `sound.h` (buzzer), `store.h` (high score).
So the **game logic is tested on a PC**: `sh tests/run.sh` (the stubs also check every draw call stays
on the screen and sends exactly w*h pixels).

## Peripherals and interrupts
| Peripheral         | Used for                                              | File |
|--------------------|-------------------------------------------------------|------|
| Timer0 (fast PWM)  | OC0 = backlight PWM (dimming); overflow ISR = 1 ms tick | power.c, timebase.c |
| Timer1 (mode 14)   | OC1A = buzzer 1, 50 % duty PWM square wave (melody)   | sound.c |
| Timer2 (CTC)       | OC2 = buzzer 2 square wave (bass, optional)           | sound.c |
| INT0 / INT1        | Blue 1 / Blue 2; INT0 also wakes from power-down      | input.c |
| SPI                | ST7789 display                                         | tft.c |
| EEPROM             | 3 high scores + learned D-pad map                     | store.c |
| Sleep (power-down) | after 5 min idle (backlight dims after 2 min)         | power.c |

ISRs: `TIMER0_OVF` (timebase.c) calls `input_tick()`, `power_tick()`, `sound_tick()`; `INT0`, `INT1` (input.c).

## Wiring (ATmega32A)
TFT: SCK PB7, MOSI PB5, CS PB4, DC PB1, RST PB0, BL PB3 | Buzzers: PD5 (OC1A), PD7 (OC2)
D-pad: PA1..PA4 = pins 39, 38, 37, 36 (which one is UP/DOWN/LEFT/RIGHT is learned by the arrow setup)
Blue 1: PD2 (INT0), Blue 2: PD3 (INT1). Buttons go pin -> GND (internal pull-ups).

## Add a game
Write `mygame.c` (start / update / resume / score), fill a `game_t` (game.h), add it to `GAMES[]` in main.c
and a slot in store.h.

## Build and flash
`make` (or `make PROFILE=1|2|3`), `make flash`. Fuses once: `make fuses` (lfuse 0x3F, hfuse 0xC1).
