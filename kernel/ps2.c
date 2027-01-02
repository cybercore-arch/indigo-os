// Драйвер контроллера PS/2: порт 0x60 данные, порт 0x64 команды и состояние.
// Байты приходят по прерываниям и ждут в очереди, пока до них дойдёт основной цикл.
#include <stdint.h>
#include "input.h"
#include "interrupts.h"
#include "io.h"
#include "layout.h"

#define PS2_DATA 0x60
#define PS2_CMD  0x64
#define QUEUE 1024

static struct { uint8_t value, mouse; } queue[QUEUE];
static volatile unsigned head, tail;

static void receive(void) {
    uint8_t status;
    while ((status = inb(PS2_CMD)) & 1) {
        uint8_t value = inb(PS2_DATA);
        if (head - tail == QUEUE) continue;          // переполнение: байт теряем
        queue[head % QUEUE].value = value;
        queue[head % QUEUE].mouse = (status & 0x20) != 0;
        head++;
    }
}

static void wait_write(void) {
    for (int i = 0; i < 100000 && (inb(PS2_CMD) & 2); i++) { }
}

static int wait_read(void) {
    for (int i = 0; i < 100000; i++)
        if (inb(PS2_CMD) & 1) return 1;
    return 0;
}

static void command(uint8_t c) { wait_write(); outb(PS2_CMD, c); }
static void data(uint8_t d) { wait_write(); outb(PS2_DATA, d); }

static void flush(void) {
    for (int i = 0; i < 64 && (inb(PS2_CMD) & 1); i++) inb(PS2_DATA);
}

static void to_mouse(uint8_t value) {
    command(0xD4);
    data(value);
    if (wait_read()) inb(PS2_DATA);          // подтверждение 0xFA
}

void input_init(void) {
    command(0xAD);                           // выключить оба порта на время настройки
    command(0xA7);
    flush();

    command(0x20);                           // прочитать настройки
    uint8_t config = wait_read() ? inb(PS2_DATA) : 0;
    config &= ~(0x10 | 0x20);                // тактирование включено
    config |= 0x01 | 0x02 | 0x40;            // прерывания, коды клавиш в наборе 1
    command(0x60);
    data(config);

    command(0xAE);
    command(0xA8);
    to_mouse(0xF6);                          // настройки мыши по умолчанию
    to_mouse(0xF4);                          // начать присылать движения
    data(0xF4);                              // включить клавиатуру
    if (wait_read()) inb(PS2_DATA);

    flush();                                 // иначе старый байт заблокирует прерывания
    irq_install(IRQ_KEYBOARD, receive);
    irq_install(IRQ_MOUSE, receive);
}

static event_t keyboard_byte(uint8_t code) {
    static int shift = 0, alt = 0, extended = 0;
    static int super = 0, combo = 0;            // Super нажат один или с другой клавишей
    event_t e = {0};
    if (code == 0xE0) { extended = 1; return e; }
    int released = code & 0x80;
    code &= 0x7F;
    if (extended && (code == 0x5B || code == 0x5C)) {     // Super (клавиша Win)
        extended = 0;
        if (!released) { if (!super) combo = 0; super = 1; return e; }
        super = 0;
        if (!combo) { e.type = EVENT_KEY; e.key = KEY_WIN; }   // нажали и отпустили одну
        return e;
    }
    if (!extended && (code == 0x2A || code == 0x36)) { shift = !released; goto check_layout; }
    if (code == 0x38) { extended = 0; alt = !released; goto check_layout; }     // оба Alt
    int long_code = extended;
    extended = 0;
    if (released) return e;

    if (super) {
        combo = 1;
        e.type = EVENT_HOTKEY;
        e.key = code | (long_code ? HOTKEY_EXTENDED : 0);
        e.shift = shift;
        return e;
    }
    if (long_code) {
        if (code == 0x48) e.key = KEY_UP;
        if (code == 0x50) e.key = KEY_DOWN;
        if (code == 0x4B) e.key = KEY_LEFT;
        if (code == 0x4D) e.key = KEY_RIGHT;
        if (code == 0x1C) e.key = KEY_ENTER;
    } else e.key = layout_char(code, shift);
    if (e.key) e.type = EVENT_KEY;
    return e;

check_layout:                                       // Alt+Shift меняет язык
    if (alt && shift && !released) {
        layout_toggle();
        e.type = EVENT_KEY;
        e.key = KEY_LAYOUT;
    }
    return e;
}

// мышь присылает пакеты по 3 байта
static event_t mouse_byte(uint8_t value) {
    static uint8_t packet[3];
    static int count = 0;
    event_t e = {0};
    if (count == 0 && !(value & 0x08)) return e;   // сбились: ждём начало пакета
    packet[count++] = value;
    if (count < 3) return e;
    count = 0;
    if (packet[0] & 0xC0) return e;                // переполнение, пакет негодный
    e.type = EVENT_MOUSE;
    e.dx = packet[1] - ((packet[0] << 4) & 0x100);
    e.dy = -(packet[2] - ((packet[0] << 3) & 0x100));
    e.left = packet[0] & 1;
    e.right = (packet[0] >> 1) & 1;
    return e;
}

int input_pending(void) { return head != tail; }

event_t input_poll(void) {
    while (input_pending()) {
        uint8_t value = queue[tail % QUEUE].value, mouse = queue[tail % QUEUE].mouse;
        tail++;
        event_t e = mouse ? mouse_byte(value) : keyboard_byte(value);
        if (e.type != EVENT_NONE) return e;
    }
    return (event_t){0};
}
