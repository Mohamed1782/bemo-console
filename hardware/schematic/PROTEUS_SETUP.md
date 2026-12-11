# BEMO – Proteus simulation setup (ATmega32A)

## 1. Parts (Proteus library)
ATMEGA32 (set package DIP-40) · 6x BUTTON · 2x SOUNDER (or BUZZER) · LED (backlight) · RES 10k not needed (internal pull-ups)
Instruments: OSCILLOSCOPE, LOGIC ANALYSER, SPI DEBUGGER (Virtual Instruments)

## 2. ATmega32 properties (double-click the chip)
- Program File: bemo.hex
- CLKDIV8 = Unprogrammed, External Crystal / Resonator High Freq, **Processor Clock Frequency = 16 MHz**
- (Without 16 MHz the timing, tones and debounce are all wrong)

## 3. Wiring (all buttons: one side to pin, other side to GND — pull-ups are internal)
| Function | Pin | Notes |
|---|---|---|
| D-pad 1..4 | PA1, PA2, PA3, PA4 | PA0 is unused |
| Blue 1 (OK/Select) | PD2 (INT0) | also wake-up from sleep |
| Blue 2 (Back/Pause) | PD3 (INT1) | |
| Buzzer 1 | PD5 (OC1A) | probe with scope: square wave = note |
| Buzzer 2 | PD7 (OC2) | bass line is OFF by default (BASS_ON=0) |
| TFT SCK | PB7 | |
| TFT MOSI | PB5 | |
| TFT CS | PB4 | |
| TFT DC | PB1 | |
| TFT RST | PB0 | |
| TFT BL (LED + 330R to GND) | PB3 (OC0) | brightness = PWM duty, dims after 2 min |
| (programming only) MISO / SS | PB6 / PB4 | not used by the game |

## 4. What you can verify in Proteus
- Buttons -> game flow (attach SPI DEBUGGER on SCK/MOSI/CS/DC to see the ST7789 command stream: 0x11, 0x3A=0x55, 0x36, 0x29, then 0x2A/0x2B/0x2C windows).
- Buzzer tones: scope on PD5; frequency = 2,000,000 / (TOP+1).
- Backlight PWM on PB3 and dimming/sleep (set the idle timers shorter in board.h for the sim).

## 5. Limitation (be aware)
Proteus has **no ST7789V3 172x320 model**. The ILI9341 TFT model uses a different init and window/offset (our offset is X+34), so it will not draw our frames correctly. The SPI DEBUGGER shows the traffic is right, but you will not see the picture in Proteus.
