// Окно "О системе"
#include <stddef.h>
#include "app.h"
#include "gfx.h"
#include "theme.h"
#include "version.h"

static void about_draw(int x, int y) {
    gfx_logo(x + 16, y + 16, 48, 2);
    gfx_text(x + 130, y + 24, OS_NAME, THEME_TEXT, FONT_BOLD);
    gfx_text(x + 130, y + 64, "Своё ядро на C", THEME_TEXT, FONT_BIG);
}

const app_t app_about = {
    .title = "О системе", .width = 380, .height = 130,
    .start_x = 320, .start_y = 220, .draw = about_draw,
};
