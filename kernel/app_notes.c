// Блокнот. Пока без сохранения: диска у нас ещё нет.
#include <stddef.h>
#include "app.h"
#include "gfx.h"
#include "input.h"
#include "theme.h"

#define COLS 48
#define ROWS 8
#define LINE_W (COLS * 8)          // ширина строки в точках

static char text[ROWS][COLS + 1];
static int row, col;

// буквы разной ширины, поэтому проверяем не только число символов
static int fits(char c) {
    char next[] = {c, 0};
    return col < COLS && gfx_text_width(text[row], FONT_SMALL) + gfx_text_width(next, FONT_SMALL) <= LINE_W;
}

static void key(int k) {
    if (k == KEY_BACKSPACE) {
        if (col) text[row][--col] = 0;
        else if (row) {
            row--;
            while (col < COLS && text[row][col]) col++;
        }
    } else if (k == KEY_ENTER) {
        if (row < ROWS - 1) { row++; col = 0; while (text[row][col]) col++; }
    } else if (k >= 32 && k < 127) {
        if (!fits((char)k) && row < ROWS - 1) { row++; col = 0; while (text[row][col]) col++; }
        if (fits((char)k)) { text[row][col++] = (char)k; text[row][col] = 0; }
    }
}

static void draw(int ox, int oy) {
    gfx_fill(ox + 4, oy + 4, COLS * 8 + 16, ROWS * 18 + 8, THEME_LIGHT);
    for (int i = 0; i < ROWS; i++) gfx_text(ox + 12, oy + 8 + i * 18, text[i], THEME_TEXT, FONT_SMALL);
    gfx_fill(ox + 12 + gfx_text_width(text[row], FONT_SMALL), oy + 8 + row * 18, 2, 16, THEME_ACCENT);
    gfx_text(ox + 8, oy + ROWS * 18 + 16, "Сохранять пока некуда: диска ещё нет", THEME_SHADOW, FONT_SMALL);
}

const app_t app_notes = {
    .title = "Блокнот", .width = COLS * 8 + 24, .height = ROWS * 18 + 38,
    .start_x = 220, .start_y = 180,
    .draw = draw, .key = key,
};
