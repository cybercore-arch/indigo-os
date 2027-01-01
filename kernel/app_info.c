// Окна "О системе" и "Проводник" (пока заглушка)
#include <stddef.h>
#include "app.h"
#include "gfx.h"
#include "theme.h"

static void about_draw(int x, int y) {
    gfx_logo(x + 16, y + 16, 48, 2);
    gfx_text(x + 130, y + 24, "Indigo OS 0.3", THEME_TEXT, 2);
    gfx_text(x + 130, y + 64, "Своё ядро на C", THEME_TEXT, 2);
}

static void files_draw(int x, int y) {
    gfx_text(x + 20, y + 30, "Проводник появится вместе с диском", THEME_TEXT, 1);
}

const app_t app_about = {
    .title = "О системе", .width = 380, .height = 130,
    .start_x = 320, .start_y = 220, .draw = about_draw,
};

const app_t app_files = {
    .title = "Проводник", .width = 320, .height = 90,
    .start_x = 360, .start_y = 260, .draw = files_draw,
};
