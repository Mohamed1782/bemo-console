/* BEMO retro arcade - Arduino Nano (ATmega328P) build.
 * Tools > Board > "Arduino Nano", Processor "ATmega328P (Old Bootloader)" for most clones. Then Upload.
 * All the real code lives in the .c/.h files next to this sketch; the .ino only hands over control. */
extern "C" void bemo_main(void);

void setup() { bemo_main(); }   /* never returns */
void loop()  {}
