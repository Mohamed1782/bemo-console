#include "board.h"

void board_init(void){
    uint8_t j = MCUCSR | (1<<JTD);             /* free PC2-PC5 from JTAG (timed sequence) */
    MCUCSR = j; MCUCSR = j;
    DDRB  = (1<<PB0)|(1<<PB1)|(1<<PB3)|(1<<PB4)|(1<<PB5)|(1<<PB7);
    PORTB = (1<<PB0)|(1<<PB4);
    DDRA  = 0x00; PORTA = 0xFF;                /* D-pad pull-ups */
    DDRC  = 0x00; PORTC = 0xFF;
    DDRD  = (1<<PD5)|(1<<PD7);                 /* buzzers */
    PORTD = 0x5F;                              /* pull-ups PD0-4,6 ; buzzers low */
}
