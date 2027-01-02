#include "clock.h"
#include "io.h"

static uint8_t cmos(uint8_t reg) {
    outb(0x70, reg);
    return inb(0x71);
}

static void read_raw(uint8_t v[6]) {
    static const uint8_t REG[6] = {9, 8, 7, 4, 2, 0};      // год, месяц, день, час, мин, сек
    for (int i = 0; i < 100000 && (cmos(0x0A) & 0x80); i++) {}   // часы сейчас обновляются
    for (int i = 0; i < 6; i++) v[i] = cmos(REG[i]);
}

uint32_t clock_now(void) {
    uint8_t v[6];
    read_raw(v);
    uint8_t format = cmos(0x0B);
    int pm = v[3] & 0x80;
    v[3] &= 0x7F;
    if (!(format & 4))                                     // числа в виде BCD
        for (int i = 0; i < 6; i++) v[i] = (uint8_t)((v[i] >> 4) * 10 + (v[i] & 15));
    if (!(format & 2)) v[3] = (uint8_t)(v[3] % 12 + (pm ? 12 : 0));   // 12-часовой формат
    return (uint32_t)(v[0] & 63) << 26 | (uint32_t)v[1] << 22 | (uint32_t)v[2] << 17
         | (uint32_t)v[3] << 12 | (uint32_t)v[4] << 6 | v[5];
}
