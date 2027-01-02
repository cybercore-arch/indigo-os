// Окно "О системе" и проверки: что будет, если что-то сломается
#include <stddef.h>
#include "app.h"
#include "gfx.h"
#include "sys.h"
#include "theme.h"
#include "ui.h"
#include "version.h"

static int confirm;                   // систему роняем только со второго щелчка

static void click(int x, int y, int button) {
    if (button != 1) return;
    if (ui_hit(x, y, 130, 116, 230)) __asm__ volatile("ud2");      // ошибка в этой программе
    if (!ui_hit(x, y, 130, 150, 230)) confirm = 0;
    else if (confirm++) sys_panic_test();                          // ошибка в ядре
}

static void draw(int x, int y) {
    gfx_logo(x + 16, y + 16, 48, 2);
    gfx_text(x + 130, y + 24, OS_NAME, THEME_TEXT, FONT_BOLD);
    gfx_text(x + 130, y + 64, "Своё ядро на C", THEME_TEXT, FONT_BIG);
    ui_button(x + 130, y + 116, 230, "Уронить эту программу", 0);
    ui_button(x + 130, y + 150, 230, confirm ? "Точно всю систему?" : "Уронить всю систему", confirm);
}

const app_t app = {
    .title = "О системе", .width = 380, .height = 194,
    .start_x = 320, .start_y = 220, .draw = draw, .click = click,
};
