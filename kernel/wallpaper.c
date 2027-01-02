#include "gfx.h"
#include "theme.h"
#include "wallpaper.h"

// смешивает два цвета: part из total
static uint32_t mix(uint32_t a, uint32_t b, int part, int total) {
    uint32_t result = 0;
    for (int shift = 0; shift < 24; shift += 8) {
        int from = a >> shift & 0xFF, to = b >> shift & 0xFF;
        result |= (uint32_t)(from + (to - from) * part / total) << shift;
    }
    return result;
}

void wallpaper_draw(int kind) {
    int w = gfx_width(), h = gfx_height();
    uint32_t base = theme->desktop, soft = mix(theme->desktop, theme->accent2, 1, 4);
    gfx_fill(0, 0, w, h, base);
    if (kind == 1) {                                  // переход сверху вниз
        for (int y = 0; y < h; y++) gfx_fill(0, y, w, 1, mix(base, theme->accent2, y, h));
    } else if (kind == 2) {                           // капли
        for (int y = 20; y < h; y += 96)
            for (int x = (y / 96 % 2) * 64 + 148; x < w; x += 128)   // слева место для значков gfx_logo(x, y, 24, 1);
    } else if (kind == 3) {                           // косые полосы
        for (int y = 0; y < h; y++)
            for (int x = -y % 64; x < w; x += 64) gfx_fill(x, y, 24, 1, soft);
    } else if (kind == 4) {                           // клетка
        for (int y = 0; y < h; y += 32)
            for (int x = y / 32 % 2 * 32; x < w; x += 64) gfx_fill(x, y, 32, 32, soft);
    }
}
