#include "layout.h"

#define KEYS 58                       // печатающие клавиши: коды 0x00..0x39

static const char PLAIN[] = "\0\0331234567890-=\b\tqwertyuiop[]\n\0asdfghjkl;'`\0\\zxcvbnm,./\0\0\0 ";
static const char SHIFT[] = "\0\033!@#$%^&*()_+\b\tQWERTYUIOP{}\n\0ASDFGHJKL:\"~\0|ZXCVBNM<>?\0\0\0 ";

// там, где стоит 0, русская раскладка не отличается от английской
static const uint16_t RU_PLAIN[KEYS] = {
    [0x10] = u'й', u'ц', u'у', u'к', u'е', u'н', u'г', u'ш', u'щ', u'з', u'х', u'ъ',
    [0x1E] = u'ф', u'ы', u'в', u'а', u'п', u'р', u'о', u'л', u'д', u'ж', u'э', u'ё',
    [0x2C] = u'я', u'ч', u'с', u'м', u'и', u'т', u'ь', u'б', u'ю', u'.',
};
static const uint16_t RU_SHIFT[KEYS] = {
    [0x03] = u'"', u'№', u';', [0x07] = u':', u'?',
    [0x10] = u'Й', u'Ц', u'У', u'К', u'Е', u'Н', u'Г', u'Ш', u'Щ', u'З', u'Х', u'Ъ',
    [0x1E] = u'Ф', u'Ы', u'В', u'А', u'П', u'Р', u'О', u'Л', u'Д', u'Ж', u'Э', u'Ё',
    [0x2B] = u'/', u'Я', u'Ч', u'С', u'М', u'И', u'Т', u'Ь', u'Б', u'Ю', u',',
};

static int russian;

void layout_toggle(void) { russian = !russian; }
int layout_is_russian(void) { return russian; }

int layout_char(uint8_t scancode, int shift) {
    if (scancode >= KEYS) return 0;
    if (russian) {
        int c = shift ? RU_SHIFT[scancode] : RU_PLAIN[scancode];
        if (c) return c;
    }
    return (uint8_t)(shift ? SHIFT[scancode] : PLAIN[scancode]);
}
