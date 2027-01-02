// Рисование в буфер из пикселей. Ядро так рисует экран, программы - своё окно.
#pragma once
#include <stdint.h>
#include "font.h"

void gfx_target(uint32_t *pixels, int width, int height);      // куда рисовать
int gfx_width(void);
int gfx_height(void);
void gfx_fill(int x, int y, int w, int h, uint32_t color);
void gfx_bevel(int x, int y, int w, int h, int pressed);   // объёмная рамка в стиле 95
void gfx_sunken(int x, int y, int w, int h, uint32_t fill);   // утопленное поле
void gfx_gradient(int x, int y, int w, int h, uint32_t from, uint32_t to);   // слева направо

// порядок как в tools/make_icons.py
typedef enum { ICON_FOLDER, ICON_MINES, ICON_PAINT, ICON_NOTES, ICON_ABOUT, ICON_POWER,
               ICON_TEXT, ICON_PICTURE, ICON_SETTINGS, ICON_TERMINAL,
               ICON_COUNT } icon_id;
void gfx_icon(int x, int y, icon_id icon, int size);        // size: 16 или 32
void gfx_blit(int x, int y, int w, int h, const uint32_t *pixels);
void gfx_set_fonts(int set);                               // см. FONT_SET_COUNT
void gfx_text(int x, int y, const char *utf8, uint32_t color, font_id font);
int gfx_text_width(const char *utf8, font_id font);
// по центру прямоугольника шириной width
void gfx_text_center(int x, int y, int width, const char *utf8, uint32_t color, font_id font);
void gfx_logo(int x, int y, int size, int scale);          // size: 24 или 48
