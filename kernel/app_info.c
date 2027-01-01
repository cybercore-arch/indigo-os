// Окна "О системе" и "Проводник" (пока заглушка)
#include <stddef.h>
#include "app.h"
#include "gfx.h"
#include "theme.h"

static void about_draw(int x, int y) {
    gfx_logo(x + 16, y + 16, 48, 2);
    gfx_text(x + 130, y + 24, "Indigo OS 0.3", THEME_TEXT, FONT_BOLD);
    gfx_text(x + 130, y + 64, "Своё ядро на C", THEME_TEXT, FONT_BIG);
}

static void files_draw(int x, int y) {
    gfx_text_center(x, y + 30, 320, "Проводник появится вместе с диском", THEME_TEXT, FONT_SMALL);
}

const app_t app_about = {
    .title = "О системе", .width = 380, .height = 130,
    .start_x = 320, .start_y = 220, .draw = about_draw,
};

const app_t app_files = {
    .title = "Проводник", .width = 320, .height = 90,
    .start_x = 360, .start_y = 260, .draw = files_draw,
};
