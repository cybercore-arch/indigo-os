#include "interrupts.h"
#include "io.h"
#include "panic.h"

#define VECTORS 48                    // 32 исключения процессора и 16 линий PIC
#define CODE 0x08
#define DATA 0x10
#define TSS_SEL 0x18

extern const uint64_t isr_table[VECTORS];

static struct { uint16_t low, selector; uint8_t ist, type; uint16_t middle; uint32_t high, zero; }
    idt[256];
static struct __attribute__((packed)) {
    uint32_t r0; uint64_t rsp[3], r1, ist[7], r2; uint16_t r3, iomap;
} tss;
static uint64_t gdt[5] = {0, 0x00AF9A000000FFFF, 0x00CF92000000FFFF};
static uint8_t fault_stack[16384] __attribute__((aligned(16)));   // на случай, если испорчен обычный
static void (*handlers[16])(void);

struct __attribute__((packed)) pointer { uint16_t limit; const void *base; };

static void load_gdt(void) {
    uint64_t base = (uint64_t)&tss, limit = sizeof(tss) - 1;
    tss.iomap = sizeof(tss);
    tss.ist[0] = (uint64_t)(fault_stack + sizeof(fault_stack));
    gdt[3] = limit | (base & 0xFFFFFF) << 16 | (uint64_t)0x89 << 40 | (base >> 24 & 0xFF) << 56;
    gdt[4] = base >> 32;
    struct pointer p = {sizeof(gdt) - 1, gdt};
    __asm__ volatile(
        "lgdt %0\n"
        "pushq %1\n"
        "leaq 1f(%%rip), %%rax\n"
        "pushq %%rax\n"
        "lretq\n"
        "1: movw %2, %%ax\n"
        "movw %%ax, %%ds\n"
        "movw %%ax, %%es\n"
        "movw %%ax, %%ss\n"
        "movw %3, %%ax\n"
        "ltr %%ax\n"
        : : "m"(p), "i"(CODE), "i"(DATA), "i"(TSS_SEL) : "rax", "memory");
}

static void load_idt(void) {
    for (int v = 0; v < VECTORS; v++) {
        uint64_t at = isr_table[v];
        idt[v].low = (uint16_t)at;
        idt[v].middle = (uint16_t)(at >> 16);
        idt[v].high = (uint32_t)(at >> 32);
        idt[v].selector = CODE;
        idt[v].type = 0x8E;
        idt[v].ist = v == 8 || v == 14 ? 1 : 0;
    }
    struct pointer p = {sizeof(idt) - 1, idt};
    __asm__ volatile("lidt %0" : : "m"(p));
}

// по умолчанию линии PIC накладываются на исключения, поэтому переносим их на 32..47
static void pic_init(void) {
    outb(0x20, 0x11); outb(0xA0, 0x11);
    outb(0x21, 32);   outb(0xA1, 40);
    outb(0x21, 4);    outb(0xA1, 2);
    outb(0x21, 1);    outb(0xA1, 1);
    outb(0x21, 0xFB); outb(0xA1, 0xFF);   // открыт только мостик ко второй половине
}

void interrupts_init(void) {
    irq_disable();
    load_gdt();
    load_idt();
    pic_init();
}

void irq_install(int irq, void (*handler)(void)) {
    handlers[irq] = handler;
    uint16_t port = irq < 8 ? 0x21 : 0xA1;
    outb(port, (uint8_t)(inb(port) & ~(1 << irq % 8)));
}

void interrupt_dispatch(const frame_t *f);

void interrupt_dispatch(const frame_t *f) {
    if (f->vector < 32) panic(f);
    int irq = (int)f->vector - 32;
    if (!handlers[irq]) {                         // ложное прерывание
        if (irq == 15) outb(0x20, 0x20);
        return;
    }
    handlers[irq]();
    if (irq >= 8) outb(0xA0, 0x20);
    outb(0x20, 0x20);
}
