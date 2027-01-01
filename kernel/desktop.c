// Пустой рабочий стол: обои, панель задач, кнопка "Пуск"
#include "gfx.h"
#include "screens.h"
#include "theme.h"

void desktop_draw(void) {
    int w = gfx_width(), h = gfx_height();
    gfx_fill(0, 0, w, h, THEME_DESKTOP);
    gfx_text(w - gfx_text_width("Indigo OS 0.1", 2) - 16, h - 78, "Indigo OS 0.1", THEME_LIGHT, 2);

    gfx_bevel(0, h - 40, w, 40, 0);
    gfx_bevel(4, h - 35, 108, 31, 0);
    gfx_logo(11, h - 32, 24, 1);
    gfx_text(42, h - 35, "Пуск", THEME_TEXT, 2);
}
