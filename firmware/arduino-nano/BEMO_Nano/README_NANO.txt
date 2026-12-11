BEMO - Arduino Nano build
==========================
Arduino IDE: open BEMO_Nano.ino -> Tools > Board: Arduino Nano -> Processor: ATmega328P (Old Bootloader for most clones) -> Upload.
Do not put these files in a sub-folder: all .c/.h stay next to the .ino.

Wiring (Nano pin -> part)
  D13 SCK, D11 MOSI, D10 CS, D8 DC, D7 RST, D5 BL   -> TFT (ST7789, 172x320)   [3.3 V TFT: 1k/2k divider on SCK, MOSI, CS, DC, RST]
  A0 A1 A2 A3  -> D-pad buttons (other side to GND)
  D2 -> Blue 1 (INT0, also wakes from sleep)    D3 -> Blue 2 (INT1)   (other side to GND)
  D9 -> buzzer + (other side to GND)
First boot shows ARROW SETUP (EEPROM empty). Hold Blue 2 while powering on to run it again.
Display size: DISPLAY_PROFILE in board.h (1 = 128x160, 2 = 172x320, 3 = 240x240).
Flash 16.4 KB of 32 KB, RAM 1.5 KB of 2 KB. Second buzzer / bass line is not available on the Nano.
