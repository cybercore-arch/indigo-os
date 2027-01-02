#include "gfx.h"
#include "icon_data.h"
#include "font_data.h"
#include "logo_data.h"
#include "theme.h"
#include "utf8.h"

static uint32_t *back;
static int width, height, fonts;

void gfx_set_fonts(int set) { fonts = set; }

void gfx_target(uint32_t *pixels, int w, int h) {
    back = pixels;
    width = w;
    height = h;
}

int gfx_width(void) { return width; }
int gfx_height(void) { return height; }

void gfx_fill(int x, int y, int w, int h, uint32_t color) {
    int x1 = x + w, y1 = y + h;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x1 > width) x1 = width;
    if (y1 > height) y1 = height;
    for (int row = y; row < y1; row++)
        for (int col = x; col < x1; col++)
            back[row * width + col] = color;
}

// рамка толщиной в точку: свет сверху слева, тень снизу справа
static void edge(int x, int y, int w, int h, uint32_t top, uint32_t bottom) {
    gfx_fill(x, y, w, 1, top);
    gfx_fill(x, y, 1, h, top);
    gfx_fill(x, y + h - 1, w, 1, bottom);
    gfx_fill(x + w - 1, y, 1, h, bottom);
}

void gfx_bevel(int x, int y, int w, int h, int pressed) {
    gfx_fill(x, y, w, h, THEME_FACE);
    edge(x, y, w, h, pressed ? THEME_BLACK : THEME_LIGHT, pressed ? THEME_LIGHT : THEME_BLACK);
    edge(x + 1, y + 1, w - 2, h - 2, pressed ? THEME_SHADOW : THEME_SHINE,
         pressed ? THEME_SHINE : THEME_SHADOW);
}

void gfx_sunken(int x, int y, int w, int h, uint32_t fill) {
    gfx_fill(x, y, w, h, fill);
    edge(x, y, w, h, THEME_SHADOW, THEME_LIGHT);
    edge(x + 1, y + 1, w - 2, h - 2, THEME_BLACK, THEME_SHINE);
}

void gfx_gradient(int x, int y, int w, int h, uint32_t from, uint32_t to) {
    for (int i = 0; i < w; i++) {
        uint32_t color = 0;
        for (int shift = 0; shift < 24; shift += 8) {
            int a = from >> shift & 0xFF, b = to >> shift & 0xFF;
            color |= (uint32_t)(a + (b - a) * i / w) << shift;
        }
        gfx_fill(x + i, y, 1, h, color);
    }
}

void gfx_icon(int x, int y, icon_id icon, int size) {
    const uint8_t *pixels = size == 32 ? ICONS_32[icon] : ICONS_16[icon];
    for (int row = 0; row < size; row++)
        for (int col = 0; col < size; col++) {
            uint8_t c = pixels[row * size + col];
            if (c) gfx_fill(x + col, y + row, 1, 1, ICON_COLORS[c]);
        }
}

// берёт следующий символ из UTF-8 строки
static uint32_t next_code(const char **s) {
    int size = utf8_size(**s);
    uint32_t code = (uint8_t)*(*s)++;
    if (size > 1) code &= 0xFF >> (size + 1);
    while (--size > 0 && ((uint8_t)**s & 0xC0) == 0x80)
        code = code << 6 | ((uint8_t)*(*s)++ & 0x3F);
    return code;
}

static const glyph_t *glyph(const font_t *font, uint32_t code) {
    for (int i = 0; i < font->count; i++)
        if (font->glyphs[i].code == code) return &font->glyphs[i];
    return &font->glyphs['?' - 32];
}

// смешивает цвет с тем, что уже нарисовано: так получается сглаживание
static void blend(int x, int y, uint32_t color, uint32_t a) {
    if (x < 0 || y < 0 || x >= width || y >= height || !a) return;
    uint32_t *px = &back[y * width + x], result = 0;
    for (int shift = 0; shift < 24; shift += 8) {
        uint32_t from = (*px >> shift) & 0xFF, to = (color >> shift) & 0xFF;
        result |= ((from * (255 - a) + to * a + 127) / 255) << shift;
    }
    *px = result;
}

void gfx_text(int x, int y, const char *s, uint32_t color, font_id id) {
    const font_t *font = &FONTS[fonts][id];
    while (*s) {
        const glyph_t *g = glyph(font, next_code(&s));
        const uint8_t *alpha = font->alpha + g->offset;
        for (int gy = 0; gy < g->height; gy++)
            for (int gx = 0; gx < g->width; gx++)
                blend(x + g->x + gx, y + g->y + gy, color, alpha[gy * g->width + gx]);
        x += g->advance;
    }
}

int gfx_text_width(const char *s, font_id id) {
    const font_t *font = &FONTS[fonts][id];
    int w = 0;
    while (*s) w += glyph(font, next_code(&s))->advance;
    return w;
}

void gfx_text_center(int x, int y, int w, const char *s, uint32_t color, font_id id) {
    gfx_text(x + (w - gfx_text_width(s, id)) / 2, y, s, color, id);
}

void gfx_logo(int x, int y, int size, int scale) {
    const uint8_t *px = size == 48 ? LOGO_48 : LOGO_24;
    int n = size == 48 ? 48 : 24;
    for (int row = 0; row < n; row++)
        for (int col = 0; col < n; col++)
            if (px[row * n + col])
                gfx_fill(x + col * scale, y + row * scale, scale, scale, LOGO_COLORS[px[row * n + col]]);
}

void gfx_blit(int x, int y, int w, int h, const uint32_t *pixels) {
    for (int row = 0; row < h; row++)
        for (int col = 0; col < w; col++)
            if (x + col >= 0 && y + row >= 0 && x + col < width && y + row < height)
                back[(y + row) * width + x + col] = pixels[row * w + col];
}
