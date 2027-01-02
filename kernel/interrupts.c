#include "interrupts.h"
#include "io.h"
#include "log.h"
#include "panic.h"
#include "proc.h"
#include "syscall.h"
#include "wm.h"
#include "notice.h"

#define VECTORS 48                    // 32 исключения процессора и 16 линий PIC
#define GATES (VECTORS + 2)           // ещё вызовы программ и уступка процессора
#define VEC_SYSCALL 0x80
#define VEC_YIELD 0x81
#define TSS_SEL 0x28

extern const uint64_t isr_table[GATES];

static struct { uint16_t low, selector; uint8_t ist, type; uint16_t middle; uint32_t high, zero; }
    idt[256];
static struct __attribute__((packed)) {
    uint32_t r0; uint64_t rsp[3], r1, ist[7], r2; uint16_t r3, iomap;
} tss;
static uint64_t gdt[7] = {0, 0x00AF9A000000FFFF, 0x00CF92000000FFFF,
                          0x00CFF2000000FFFF, 0x00AFFA000000FFFF};
static uint8_t fault_stack[16384] __attribute__((aligned(16)));   // на случай, если испорчен обычный
static void (*handlers[16])(void);

struct __attribute__((packed)) pointer { uint16_t limit; const void *base; };

static void load_gdt(void) {
    uint64_t base = (uint64_t)&tss, limit = sizeof(tss) - 1;
    tss.iomap = sizeof(tss);
    tss.ist[0] = (uint64_t)(fault_stack + sizeof(fault_stack));
    gdt[5] = limit | (base & 0xFFFFFF) << 16 | (uint64_t)0x89 << 40 | (base >> 24 & 0xFF) << 56;
    gdt[6] = base >> 32;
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
        : : "m"(p), "i"(SEL_KCODE), "i"(SEL_KDATA), "i"(TSS_SEL) : "rax", "memory");
}

static void load_idt(void) {
    for (int i = 0; i < GATES; i++) {
        int v = i < VECTORS ? i : VEC_SYSCALL + i - VECTORS;
        uint64_t at = isr_table[i];
        idt[v].low = (uint16_t)at;
        idt[v].middle = (uint16_t)(at >> 16);
        idt[v].high = (uint32_t)(at >> 32);
        idt[v].selector = SEL_KCODE;
        idt[v].type = v == VEC_SYSCALL ? 0xEE : 0x8E;    // 0xEE - можно звать из программ
        idt[v].ist = v == 8 ? 1 : 0;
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

void interrupts_set_stack(uint64_t top) { tss.rsp[0] = top; }

static void hardware(int irq) {
    if (!handlers[irq]) {                         // ложное прерывание
        if (irq == 15) outb(0x20, 0x20);
        return;
    }
    handlers[irq]();
    if (irq == IRQ_KEYBOARD || irq == IRQ_MOUSE) proc_wake_desktop();
    if (irq >= 8) outb(0xA0, 0x20);
    outb(0x20, 0x20);
}

// ошибка в программе: закрываем только её
static void program_fault(const frame_t *f) {
    log_text("программа сломалась: ");
    log_text(proc_current()->title);
    log_hex(" вектор ", f->vector);
    log_hex("адрес ", f->rip);
    notice_crash(proc_current()->title);
    proc_kill(proc_current_id());
}

frame_t *interrupt_dispatch(frame_t *f);

// возвращает регистры той задачи, которая продолжит работу
frame_t *interrupt_dispatch(frame_t *f) {
    if (f->vector < 32) {
        if (!(f->cs & 3)) panic(f);               // сломалось само ядро
        program_fault(f);
    } else if (f->vector == VEC_SYSCALL) {
        syscall(f);
    } else if (f->vector != VEC_YIELD) {
        hardware((int)f->vector - 32);
    }
    return proc_schedule(f);
}
