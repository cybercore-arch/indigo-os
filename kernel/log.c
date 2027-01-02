#include "io.h"
#include "log.h"

#define COM1 0x3F8

void log_init(void) {
    outb(COM1 + 1, 0);
    outb(COM1 + 3, 0x80);
    outb(COM1, 1);
    outb(COM1 + 1, 0);
    outb(COM1 + 3, 0x03);
}

static void put(char c) {
    for (int i = 0; i < 100000 && !(inb(COM1 + 5) & 0x20); i++) {}
    outb(COM1, (uint8_t)c);
}

void log_text(const char *s) {
    while (*s) put(*s++);
}

void log_hex(const char *label, uint64_t value) {
    log_text(label);
    for (int shift = 60; shift >= 0; shift -= 4) put("0123456789ABCDEF"[value >> shift & 15]);
    put('\n');
}
