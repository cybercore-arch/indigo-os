#include "field.h"
#include "gfx.h"
#include "keys.h"
#include "theme.h"
#include "utf8.h"

void field_key(char text[FIELD_SIZE], int k) {
    if (k == KEY_BACKSPACE) { utf8_chop(text); return; }
    if (k < 32 || (k >= KEY_UP && k <= KEY_LAYOUT)) return;
    int n = 0;
    while (text[n]) n++;
    char c[4];
    int size = utf8_encode(k, c);
    if (n + size < FIELD_SIZE)
        for (int i = 0; i <= size; i++) text[n + i] = c[i];
}

void field_draw(int x, int y, int width, const char *text, int focused, int secret) {
    char stars[FIELD_SIZE];
    if (secret) {
        int n = 0;
        for (const char *s = text; *s; s += utf8_size(*s)) stars[n++] = '*';
        stars[n] = 0;
        text = stars;
    }
    gfx_sunken(x, y, width, 28, THEME_LIGHT);
    gfx_text(x + 8, y + 6, text, THEME_TEXT, FONT_SMALL);
    if (focused) gfx_fill(x + 8 + gfx_text_width(text, FONT_SMALL), y + 6, 2, 16, theme->accent);
}
