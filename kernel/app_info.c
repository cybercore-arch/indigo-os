// Окно "О системе"
#include <stddef.h>
#include "app.h"
#include "gfx.h"
#include "panic.h"
#include "theme.h"
#include "ui.h"
#include "version.h"

static int confirm;                   // падаем только со второго щелчка

static void about_open(void) { confirm = 0; }

static void about_click(int x, int y, int button) {
    if (button != 1 || !ui_hit(x, y, 130, 116, 230)) { confirm = 0; return; }
    if (confirm++) panic_test();
}

static void about_draw(int x, int y) {
    gfx_logo(x + 16, y + 16, 48, 2);
    gfx_text(x + 130, y + 24, OS_NAME, THEME_TEXT, FONT_BOLD);
    gfx_text(x + 130, y + 64, "Своё ядро на C", THEME_TEXT, FONT_BIG);
    ui_button(x + 130, y + 116, 230, confirm ? "Точно уронить?" : "Проверить экран ошибки", confirm);
}

const app_t app_about = {
    .title = "О системе", .width = 380, .height = 160,
    .start_x = 320, .start_y = 220, .draw = about_draw,
    .open = about_open, .click = about_click,
};
