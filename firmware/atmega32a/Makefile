# make        -> bemo.hex      make PROFILE=1|2|3 (display size)      make flash
PROFILE ?= 2                 # 1=128x160  2=172x320 (real 1.47")  3=240x240
SRC      = $(wildcard src/*.c)
HDR      = $(wildcard src/*.h)
CFLAGS   = -mmcu=atmega32 -Os -Wall -Wextra -std=gnu99 -ffunction-sections -fdata-sections -Wl,--gc-sections -Isrc -DDISPLAY_PROFILE=$(PROFILE)

all: bemo.hex
bemo.elf: $(SRC) $(HDR)
	avr-gcc $(CFLAGS) -o $@ $(SRC)
bemo.hex: bemo.elf
	avr-objcopy -O ihex -R .eeprom $< $@
	avr-size --format=avr --mcu=atmega32 $<

flash: bemo.hex
	avrdude -c usbasp -p m32 -U flash:w:$<:i
# once, after the crystal + 2x22pF are soldered:
fuses:
	avrdude -c usbasp -p m32 -U lfuse:w:0x3F:m -U hfuse:w:0xC1:m
clean:
	rm -f *.elf *.hex
