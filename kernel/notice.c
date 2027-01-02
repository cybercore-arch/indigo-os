#include "abi.h"
#include "gfx.h"
#include "notice.h"
#include "theme.h"

static char name[TITLE_BYTES];
static int shown;

void notice_crash(const char *program) {
    for (int i = 0; i < TITLE_BYTES; i++) name[i] = program[i];
    name[TITLE_BYTES - 1] = 0;
    shown = 1;
}

void notice_draw(void) {
    if (!shown) return;
    int w = 420, x = (gfx_width() - w) / 2, y = gfx_height() / 2 - 80;
    gfx_bevel(x, y, w, 150, 0);
    gfx_gradient(x + 4, y + 4, w - 8, 28, theme->accent, theme->accent2);
    gfx_text(x + 12, y + 2, name, THEME_LIGHT, FONT_BOLD);
    gfx_text_center(x, y + 48, w, "Программа сломалась и была закрыта.", THEME_TEXT, FONT_SMALL);
    gfx_text_center(x, y + 70, w, "Остальная система работает.", THEME_TEXT, FONT_SMALL);
    gfx_text_center(x, y + 112, w, "Щёлкни, чтобы закрыть", THEME_SHADOW, FONT_SMALL);
}

int notice_click(void) {
    int was = shown;
    shown = 0;
    return was;
}
