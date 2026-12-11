# Programming the ATmega32A with a USBASP (Windows)

1. **Driver.** Plug the USBASP, run Zadig, *Options → List All Devices*, pick *USBasp*, install
   *libusb-win32* (or libusbK). If avrdude already talks to the programmer, do not reinstall the driver.
2. **avrdude.** Unzip a Windows build of avrdude next to `bemo_atmega32a.hex`.
3. **Wiring** (USBASP 10-pin → chip): MOSI 1→pin 6, RESET 5→pin 9, SCK 7→pin 8, MISO 9→pin 7,
   VCC 2→pin 10, GND →pin 11. Also AVCC (pin 30) → VCC and pin 31 → GND. Disconnect the display and the
   battery while programming.
4. **Check the connection** (read-only): `avrdude -c usbasp -p m32` must print signature `0x1e9502`.
5. **Fuses — once per fresh chip, only after the crystal and both 22 pF are fitted:**
   `avrdude -c usbasp -p m32 -U lfuse:w:0x3F:m -U hfuse:w:0xC1:m`
   (external crystal, BOD 4.0 V, JTAG off, EEPROM preserved on chip erase). Wrong fuses can lock the chip out.
6. **Flash:** `avrdude -c usbasp -p m32 -U flash:w:bemo_atmega32a.hex:i` — wait for *verified*.

## If the signature reads `FF FF FF`

- A **new chip runs from its internal 1 MHz clock**, so the programming clock must be slow (< 250 kHz).
  Cheap USBASP clones with old firmware ignore `-B`; close their *slow SCK* jumper (often JP3) instead.
- The chip needs 5 V on VCC and a solid common ground; check pins 10, 11, 30, 31 and the RESET wire (pin 9
  should be pulled to ~0 V while avrdude runs).
- Do **not** use `-F` to force a write on a chip that does not answer.
- Try a second programmer, or put the same programmer on a chip that is known to work, to see whether the
  problem is the programmer or the target.

## Proteus
See [`schematic/PROTEUS_SETUP.md`](schematic/PROTEUS_SETUP.md). The ST7789V3 has no Proteus model.
