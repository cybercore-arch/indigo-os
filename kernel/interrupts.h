// Прерывания: таблицы процессора (GDT, IDT) и контроллер прерываний (PIC)
#pragma once
#include <stdint.h>

// селекторы сегментов; младшие 3 у программ - уровень прав
#define SEL_KCODE 0x08
#define SEL_KDATA 0x10
#define SEL_UDATA 0x1B
#define SEL_UCODE 0x23

#define IRQ_TIMER 0
#define IRQ_KEYBOARD 1
#define IRQ_MOUSE 12

// регистры в том порядке, в каком их сохраняет isr.S
typedef struct {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8, rbp, rdi, rsi, rdx, rcx, rbx, rax;
    uint64_t vector, error, rip, cs, rflags, rsp, ss;
} frame_t;

void interrupts_init(void);                          // всё замаскировано и выключено
void interrupts_set_stack(uint64_t top);             // стек ядра для текущей программы
void irq_install(int irq, void (*handler)(void));    // назначить и разрешить
static inline void irq_enable(void) { __asm__ volatile("sti"); }
static inline void irq_disable(void) { __asm__ volatile("cli"); }
// уснуть до прерывания; вызывать при выключенных, вернётся с включёнными
static inline void irq_wait(void) { __asm__ volatile("sti; hlt"); }
