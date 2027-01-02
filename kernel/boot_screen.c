// Загрузочный экран с прогрессбаром
#include "gfx.h"
#include "screens.h"
#include "theme.h"

static void centered(int y, const char *text, uint32_t color, font_id font) {
    gfx_text_center(0, y, gfx_width(), text, color, font);
}

void boot_screen_draw(int percent) {
    int w = gfx_width(), h = gfx_height();
    gfx_fill(0, 0, w, h, THEME_BOOT_BG);
    gfx_logo((w - 192) / 2, h / 2 - 240, 48, 4);
    centered(h / 2 - 30, "Indigo OS", THEME_BOOT_FG, FONT_TITLE);
    centered(h / 2 + 80, "Запуск системы...", THEME_BOOT_FG, FONT_BIG);

    int bar_w = 404, x = (w - bar_w) / 2, y = h / 2 + 130;
    gfx_fill(x, y, bar_w, 28, THEME_BOOT_FG);
    gfx_fill(x + 2, y + 2, bar_w - 4, 24, THEME_LIGHT);
    for (int i = 0; i < percent / 5; i++)          // 20 пиксельных "кирпичиков"
        gfx_fill(x + 4 + i * 20, y + 4, 16, 20, theme->accent);
}
