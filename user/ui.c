#include "gfx.h"
#include "theme.h"
#include "ui.h"

void ui_button(int x, int y, int width, const char *label, int pressed) {
    gfx_bevel(x, y, width, 28, pressed);
    int push = pressed ? 1 : 0;                  // нажатая подпись чуть смещается
    gfx_text_center(x + push, y + 6 + push, width, label, THEME_TEXT, FONT_SMALL);
}

int ui_hit(int px, int py, int x, int y, int width) {
    return px >= x && px < x + width && py >= y && py < y + 28;
}
