// Описание шрифта. Чтобы добавить свой, достаточно подготовить такую же таблицу.
#pragma once
#include <stdint.h>

typedef enum { FONT_SMALL, FONT_BIG, FONT_BOLD, FONT_TITLE, FONT_COUNT } font_id;

typedef struct {
    uint16_t code;              // номер символа в Unicode
    uint8_t advance;            // на сколько сдвинуться к следующей букве
    int8_t x, y;                // смещение картинки от левого верхнего угла
    uint8_t width, height;
    uint32_t offset;            // где картинка лежит в alpha
} glyph_t;

typedef struct {
    int line_height;
    int count;
    const glyph_t *glyphs;
    const uint8_t *alpha;       // прозрачность точек, 0..255
} font_t;

// номер набора (пиксельный, гладкий, терминал) и начертания
extern const font_t FONTS[3][FONT_COUNT];
