// Драйвер диска IDE (ATA) в режиме PIO: просто и без прерываний
#include "disk.h"
#include "io.h"

#define TIMEOUT 3000000
#define ERR 0x01
#define DRQ 0x08
#define DF  0x20
#define BSY 0x80

static uint16_t base, ctrl;
static uint8_t drive;                 // 0 - master, 1 - slave
static uint32_t total;

static void delay(void) {             // 400 нс, чтобы диск успел ответить
    for (int i = 0; i < 4; i++) inb(ctrl);
}

static int wait(uint8_t need) {
    for (int i = 0; i < TIMEOUT; i++) {
        uint8_t s = inb(base + 7);
        if (s & BSY) continue;
        if (s & (ERR | DF)) return 0;
        if ((s & need) == need) return 1;
    }
    return 0;
}

static void read_words(void *buf) {
    long n = SECTOR / 2;
    __asm__ volatile("rep insw" : "+D"(buf), "+c"(n) : "d"(base) : "memory");
}

static void write_words(const void *buf) {
    long n = SECTOR / 2;
    __asm__ volatile("rep outsw" : "+S"(buf), "+c"(n) : "d"(base) : "memory");
}

static uint32_t identify(void) {
    outb(base + 6, (uint8_t)(0xA0 | drive << 4));
    delay();
    for (int port = 2; port <= 5; port++) outb(base + port, 0);
    outb(base + 7, 0xEC);
    delay();
    uint8_t s = inb(base + 7);
    if (s == 0 || s == 0xFF) return 0;                  // никого нет
    for (int i = 0; i < TIMEOUT && (inb(base + 7) & BSY); i++) {}
    if (inb(base + 4) || inb(base + 5)) return 0;       // это не диск (например, CD)
    if (!wait(DRQ)) return 0;
    uint16_t info[SECTOR / 2];
    read_words(info);
    return info[60] | (uint32_t)info[61] << 16;
}

uint32_t disk_init(void) {
    static const uint16_t BASE[2] = {0x1F0, 0x170}, CTRL[2] = {0x3F6, 0x376};
    for (int i = 0; i < 4; i++) {
        base = BASE[i / 2];
        ctrl = CTRL[i / 2];
        drive = (uint8_t)(i % 2);
        outb(ctrl, 2);                                  // прерывания не нужны
        total = identify();
        if (total) return total;
    }
    return 0;
}

static int command(uint32_t lba, uint8_t cmd) {
    if (!wait(0)) return 0;
    outb(base + 6, (uint8_t)(0xE0 | drive << 4 | (lba >> 24 & 0x0F)));
    delay();
    outb(base + 2, 1);
    outb(base + 3, (uint8_t)lba);
    outb(base + 4, (uint8_t)(lba >> 8));
    outb(base + 5, (uint8_t)(lba >> 16));
    outb(base + 7, cmd);
    delay();
    return 1;
}

int disk_read(uint32_t lba, void *buf, uint32_t count) {
    uint8_t *p = buf;
    for (uint32_t i = 0; i < count; i++, p += SECTOR) {
        if (lba + i >= total || !command(lba + i, 0x20) || !wait(DRQ)) return 0;
        read_words(p);
    }
    return 1;
}

int disk_write(uint32_t lba, const void *buf, uint32_t count) {
    const uint8_t *p = buf;
    for (uint32_t i = 0; i < count; i++, p += SECTOR) {
        if (lba + i >= total || !command(lba + i, 0x30) || !wait(DRQ)) return 0;
        write_words(p);
        if (!wait(0)) return 0;
    }
    outb(base + 7, 0xE7);                               // сбросить кэш диска
    delay();
    return wait(0);
}
