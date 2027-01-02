#include "interrupts.h"
#include "io.h"
#include "proc.h"
#include "timer.h"

#define HZ 100
#define DIVISOR (1193182 / HZ)

static volatile uint64_t ticks;

static void tick(void) {
    if (++ticks % HZ == 0) proc_wake_desktop();       // раз в секунду: проверить часы
}

void timer_init(void) {
    outb(0x43, 0x36);                 // канал 0, повторять
    outb(0x40, DIVISOR & 0xFF);
    outb(0x40, DIVISOR >> 8);
    irq_install(IRQ_TIMER, tick);
}

void timer_wait_ms(uint32_t ms) {
    uint64_t end = ticks + (ms * HZ + 999) / 1000;
    while (ticks < end) __asm__ volatile("hlt");
}
