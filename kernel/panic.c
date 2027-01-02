#include "gfx.h"
#include "io.h"
#include "log.h"
#include "screen.h"
#include "panic.h"

#define BG 0x1E0F5C
#define FG 0xFFFFFF
#define SOFT 0xCDC5F0

static const char *reason(uint64_t vector) {
    switch (vector) {
    case 0: return "деление на ноль";
    case 6: return "неизвестная команда процессору";
    case 8: return "ошибка во время обработки ошибки";
    case 13: return "нарушение защиты";
    case 14: return "обращение к несуществующей памяти";
    default: return "исключение процессора";
    }
}

static void hex(char *out, uint64_t value, int digits) {
    for (int i = digits - 1; i >= 0; i--, value >>= 4) out[i] = "0123456789ABCDEF"[value & 15];
}

static void line(int y, const char *text, uint32_t color, font_id font) {
    gfx_text_center(0, y, gfx_width(), text, color, font);
}

static _Noreturn void reboot(void) {
    outb(0x64, 0xFE);                               // сброс через контроллер клавиатуры
    struct __attribute__((packed)) { uint16_t limit; uint64_t base; } none = {0, 0};
    __asm__ volatile("lidt %0; int3" : : "m"(none));   // не вышло: тройная ошибка
    for (;;) __asm__ volatile("hlt");
}

static void wait_enter(void) {
    for (int i = 0; i < 64 && (inb(0x64) & 1); i++) inb(0x60);
    for (;;) {
        if (!(inb(0x64) & 1)) continue;
        int mouse = inb(0x64) & 0x20;
        if (inb(0x60) == 0x1C && !mouse) return;
    }
}

void panic(const frame_t *f) {
    static int already;
    irq_disable();
    if (already++) for (;;) __asm__ volatile("hlt");   // сломался сам экран ошибки

    log_hex("ядро сломалось, вектор ", f->vector);
    log_hex("адрес ", f->rip);
    uint64_t address;
    __asm__ volatile("mov %%cr2, %0" : "=r"(address));
    char where[] = "код 00, ошибка 00000000, адрес 0000000000000000";
    char memory[] = "память 0000000000000000";
    // позиции считаются в байтах, а русская буква занимает два
    int at = 0;
    while (where[at] != '0') at++;
    hex(where + at, f->vector, 2);
    at += 2; while (where[at] != '0') at++;
    hex(where + at, f->error, 8);
    at += 8; while (where[at] != '0') at++;
    hex(where + at, f->rip, 16);
    at = 0; while (memory[at] != '0') at++;
    hex(memory + at, address, 16);

    int h = gfx_height();
    gfx_fill(0, 0, gfx_width(), h, BG);
    gfx_logo((gfx_width() - 96) / 2, h / 2 - 270, 48, 2);
    line(h / 2 - 150, "Что-то сломалось", FG, FONT_TITLE);
    line(h / 2 - 20, "Indigo остановилась, чтобы ничего не испортить.", SOFT, FONT_BIG);
    line(h / 2 + 12, "Сохранённые файлы на диске, несохранённое потеряно.", SOFT, FONT_BIG);
    line(h / 2 + 70, reason(f->vector), FG, FONT_BOLD);
    line(h / 2 + 120, where, SOFT, FONT_SMALL);
    if (f->vector == 14) line(h / 2 + 142, memory, SOFT, FONT_SMALL);
    line(h / 2 + 200, "Нажми Enter, чтобы перезагрузить", FG, FONT_BIG);
    screen_present();
    wait_enter();
    reboot();
}

void panic_test(void) { __asm__ volatile("ud2"); }
