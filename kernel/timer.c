// Простая пауза на таймере PIT (канал 2). Прерывания появятся позже.
#include <stdint.h>
#include "io.h"
#include "timer.h"

static void wait_ticks(uint16_t ticks) {
    uint8_t gate = (inb(0x61) & 0xFD) | 0x01;
    outb(0x61, gate);
    outb(0x43, 0xB0);                  // канал 2, режим 0
    outb(0x42, ticks & 0xFF);
    outb(0x42, ticks >> 8);
    for (uint32_t guard = 0; !(inb(0x61) & 0x20) && guard < 10000000; guard++) { }
}

void timer_wait_ms(int ms) {
    while (ms-- > 0) wait_ticks(1193);  // 1193 тика = 1 мс
}
