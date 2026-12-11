#include "store.h"

/* one struct = one fixed EEPROM layout (the old single-file build used other addresses, so the
 * saved arrow map and snake score are re-learned once after flashing this version):
 *   0 snake hi, 2 snake check, 4 arrow map, 5 map check, 6 tetris hi, 8 tetris check, 10 invaders hi, 12 invaders check */
struct ee_layout {
    uint16_t hi0, chk0;                          /* snake  */
    uint8_t  map, map_chk;                       /* 4 x 2-bit direction codes */
    uint16_t hi1, chk1;                          /* tetris */
    uint16_t hi2, chk2;                          /* space invaders */
};
static struct ee_layout EEMEM ee;
static uint16_t *const HI[HI_COUNT]  = { &ee.hi0,  &ee.hi1,  &ee.hi2  };
static uint16_t *const CHK[HI_COUNT] = { &ee.chk0, &ee.chk1, &ee.chk2 };
#define MAP_SIG 0xA5

uint16_t store_hi(uint8_t slot){                 /* value is valid only if it matches its complement */
    uint16_t h = eeprom_read_word(HI[slot]), c = eeprom_read_word(CHK[slot]);
    return ((h ^ c) == 0xFFFF && h <= 9999) ? h : 0;
}
void store_hi_set(uint8_t slot, uint16_t v){
    eeprom_update_word(HI[slot], v);
    eeprom_update_word(CHK[slot], ~v);
}

bool store_map_load(uint8_t m[4]){
    uint8_t p = eeprom_read_byte(&ee.map), c = eeprom_read_byte(&ee.map_chk);
    uint8_t seen = 0;
    for(uint8_t i = 0; i < 4; i++) seen |= 1 << ((p >> (2 * i)) & 3);
    if((uint8_t)(p ^ c) != MAP_SIG || seen != 0x0F) return false;      /* must be a permutation of 0..3 */
    for(uint8_t i = 0; i < 4; i++) m[i] = (p >> (2 * i)) & 3;
    return true;
}
void store_map_save(const uint8_t m[4]){
    uint8_t p = 0;
    for(uint8_t i = 0; i < 4; i++) p |= m[i] << (2 * i);
    eeprom_update_byte(&ee.map, p);
    eeprom_update_byte(&ee.map_chk, p ^ MAP_SIG);
}
