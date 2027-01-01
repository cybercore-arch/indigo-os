// Загрузочный экран с прогрессбаром
#include "gfx.h"
#include "screens.h"
#include "theme.h"

static void centered(int y, const char *text, uint32_t color, int scale) {
    gfx_text((gfx_width() - gfx_text_width(text, scale)) / 2, y, text, color, scale);
}

void boot_screen_draw(int percent) {
    int w = gfx_width(), h = gfx_height();
    gfx_fill(0, 0, w, h, THEME_BOOT_BG);
    gfx_logo((w - 192) / 2, h / 2 - 240, 48, 4);
    centered(h / 2 - 30, "Indigo OS", THEME_BOOT_FG, 6);
    centered(h / 2 + 80, "Запуск системы...", THEME_BOOT_FG, 2);

    int bar_w = 404, x = (w - bar_w) / 2, y = h / 2 + 130;
    gfx_fill(x, y, bar_w, 28, THEME_BOOT_FG);
    gfx_fill(x + 2, y + 2, bar_w - 4, 24, THEME_LIGHT);
    for (int i = 0; i < percent / 5; i++)          // 20 пиксельных "кирпичиков"
        gfx_fill(x + 4 + i * 20, y + 4, 16, 20, THEME_ACCENT);
}
