#include "gfx.h"
#include "font_data.h"
#include "logo_data.h"
#include "theme.h"
#include "utf8.h"

static uint32_t back[GFX_MAX_W * GFX_MAX_H];
static uint8_t *screen;
static int width, height, pitch;

void gfx_init(void *framebuffer, int w, int h, int pitch_bytes) {
    screen = framebuffer;
    width = w > GFX_MAX_W ? GFX_MAX_W : w;
    height = h > GFX_MAX_H ? GFX_MAX_H : h;
    pitch = pitch_bytes;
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

void gfx_bevel(int x, int y, int w, int h, int pressed) {
    uint32_t top = pressed ? THEME_SHADOW : THEME_LIGHT;
    uint32_t bottom = pressed ? THEME_LIGHT : THEME_SHADOW;
    gfx_fill(x, y, w, h, THEME_FACE);
    gfx_fill(x, y, w, 2, top);
    gfx_fill(x, y, 2, h, top);
    gfx_fill(x, y + h - 2, w, 2, bottom);
    gfx_fill(x + w - 2, y, 2, h, bottom);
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
    const font_t *font = &FONTS[id];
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
    const font_t *font = &FONTS[id];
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

void gfx_present(void) {
    for (int y = 0; y < height; y++) {
        uint32_t *line = (uint32_t *)(screen + (uint64_t)y * pitch);
        for (int x = 0; x < width; x++) line[x] = back[y * width + x];
    }
}
