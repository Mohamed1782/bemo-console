#include "board.h"

void board_init(void){
    ADCSRA = 0;                                            /* ADC off (saves power) */
    DDRB  |= (1<<PB0)|(1<<PB1)|(1<<PB2)|(1<<PB3)|(1<<PB5); /* DC, buzzer, CS, MOSI, SCK */
    PORTB |= (1<<PB2);                                     /* CS idle high */
    PORTB &= ~(1<<PB1);
    DDRC  &= ~0x0F;  PORTC |= 0x0F;                        /* D-pad A0..A3 with pull-ups */
    DDRD  |= (1<<PD5)|(1<<PD7);                            /* backlight, TFT reset */
    DDRD  &= ~((1<<PD2)|(1<<PD3));
    PORTD |= (1<<PD2)|(1<<PD3)|(1<<PD7);                   /* Blue1/Blue2 pull-ups, reset high */
}
