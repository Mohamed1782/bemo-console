# Pin map

`board.h` is the single source of truth (`firmware/*/board.h`). Buttons connect pin → GND (internal pull-ups).

| Function | ATmega32A (DIP-40) | Arduino Nano |
|---|---|---|
| TFT SCK | PB7 (pin 8) | D13 |
| TFT MOSI (SDA) | PB5 (pin 6) | D11 |
| TFT CS | PB4 (pin 5) | D10 |
| TFT DC | PB1 (pin 2) | D8 |
| TFT RST | PB0 (pin 1) | D7 |
| TFT backlight (PWM, dim) | PB3 / OC0 (pin 4) | D5 / OC0B |
| D-pad ×4 | PA1…PA4 (pins 39…36) | A0…A3 |
| Blue 1 (select, pause, wake) | PD2 / INT0 (pin 16) | D2 / INT0 |
| Blue 2 (back, reset high score) | PD3 / INT1 (pin 17) | D3 / INT1 |
| Buzzer 1 (melody, Timer1 mode 14) | PD5 / OC1A (pin 19) | D9 / OC1A |
| Buzzer 2 (bass, optional `BASS_ON`) | PD7 / OC2 (pin 21) | not available |
| ISP | MOSI 6, MISO 7, SCK 8, RESET 9 | — |
| Clock | 16 MHz crystal on XTAL1/XTAL2 (pins 13/12) + 2×22 pF | board crystal |

Power: LiPo → switch → Type-C charge/boost module → 5 V rail. AVCC (pin 30) to VCC, pin 31 to GND.
The ST7789 module is a 3.3 V part: use the module with an on-board regulator, or 3.3 V LDO plus 1 k/2 k
dividers on SCK, MOSI, CS, DC, RST.
Display profiles in `board.h`: 1 = 128×160, 2 = 172×320 (1.47", X offset 34), 3 = 240×240.
