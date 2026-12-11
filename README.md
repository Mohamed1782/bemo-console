# BEMO — handheld retro arcade on an ATmega32A

[![CI](../../actions/workflows/ci.yml/badge.svg)](../../actions/workflows/ci.yml)

A pocket game console built from bare parts for the *Microcontroller and Interfacing* course
(Egyptian Chinese University): an **ATmega32A** at 16 MHz drives a 1.47" colour TFT over SPI, reads a
D-pad and two blue buttons, plays 8-bit music on a buzzer, and runs three games — **Snake, Tetris,
Space Invaders** — with a separate EEPROM high score for each. It dims after 2 min idle and goes to
power-down after 5 min (Blue 1 wakes it). Everything is written in C on top of avr-libc, no Arduino.

<p align="center">
  <img src="docs/images/bemo_menu.jpg" alt="BEMO running the game menu" width="46%">
  <img src="docs/images/bemo_printed_case.jpg" alt="The printed case, front" width="46%">
</p>

```
 BEMO menu --Blue 1--> game --Blue 2--> game menu --Blue 2--> BEMO menu
   UP/DOWN choose        Blue 1 = pause      Blue 1 = new game
   Blue 2 = reset the highlighted game's high score
```

## What is in this repo

| Folder | Contents |
|---|---|
| [`firmware/atmega32a`](firmware/atmega32a) | The real firmware (layered C, `make`), host tests of the game logic, architecture notes |
| [`firmware/arduino-nano`](firmware/arduino-nano) | Same firmware ported to an Arduino Nano (ATmega328P) as an Arduino IDE sketch |
| [`hardware`](hardware) | Pin map, schematic drawing, programming guide, Proteus notes |
| [`cad`](cad) | Parametric 3D-printable case (CadQuery): STL/STEP, print plates, previews, build sheet |
| [`docs`](docs) | Discussion guide |
| [`releases`](releases) | Pre-built `bemo_atmega32a.hex` |

## Quick start

**ATmega32A** (needs `avr-gcc`, `avr-libc`, `avrdude`, a USBASP):
```sh
cd firmware/atmega32a
make                  # builds bemo.hex  (make PROFILE=1|2|3 picks the display size)
make fuses            # ONCE, only after the 16 MHz crystal + 2x22 pF are fitted
make flash
sh tests/run.sh       # game-logic tests on the PC, no hardware
```
No toolchain? Flash the ready file: `avrdude -c usbasp -p m32 -U flash:w:releases/bemo_atmega32a.hex:i`.
Read [`hardware/PROGRAMMING.md`](hardware/PROGRAMMING.md) first if the programmer does not detect the chip.

**Arduino Nano**: open `firmware/arduino-nano/BEMO_Nano/BEMO_Nano.ino` in the Arduino IDE, board
*Arduino Nano*, upload. Wiring is in [`hardware/PINOUT.md`](hardware/PINOUT.md).

**Case**: `cd cad && pip install -r requirements.txt && python case.py && python plates.py` — see [`cad/README.md`](cad/README.md).

## The case

<p align="center">
  <img src="docs/images/case_render_assembled.png" alt="Case, assembled (CAD render)" width="48%">
  <img src="docs/images/case_render_exploded.png" alt="Case, exploded: back shell, front shell, bezel (CAD render)" width="48%">
</p>

Back shell, front shell and a separate bezel, held by four M2.5 screws. More views (sections, X-ray fit) are in [`cad/preview`](cad/preview).

## Design in one paragraph

Strict layers, each calling only the one below: `main.c` (menus, flow) → games (`snake.c`, `tetris.c`,
`invaders.c`, pure logic + drawing behind the `game_t` contract) → `ui.c` → drivers (`tft`, `input`,
`sound`, `power`, `store`, `timebase`) → `board.h` (the **only** file that knows the wiring). A 976 Hz
Timer0 tick runs the debounce, the music sequencer and the idle counter; the games run in the
foreground loop. Details and the peripheral table: [`firmware/atmega32a/README.md`](firmware/atmega32a/README.md).

## Honest status / known limits

- The ATmega32A firmware is the reference build. The **Nano port compiles and links against the official
  Arduino AVR core, but has not been run on a real Nano**. It has one buzzer only (no bass line).
- The **case was printed once**. The bezel came out too tall and was trimmed by hand; the display height
  used in the CAD (`DISPLAY_TOP = 21.5 mm`) was read from photos (±1.5 mm) and must be re-measured with a
  caliper before the next print. Print the fit `coupon` first.
- **Proteus has no ST7789V3 172×320 model**, so the picture cannot be simulated there; the schematic in
  `hardware/schematic` is a drawing, not a Proteus capture.
- Battery capacity (350 vs 600 mAh) was never confirmed.
- PA0 of the original chip is damaged, so the D-pad uses PA1…PA4; the physical-to-logical mapping is learned
  on first boot (ARROW SETUP) and stored in EEPROM. Hold Blue 2 while powering on to redo it.

## Author

Mohamed Hossam

## License

MIT for the code and CAD scripts — see [`LICENSE`](LICENSE).
