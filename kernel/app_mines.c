// Сапёр: левая кнопка открывает, правая ставит флаг
#include <stddef.h>
#include <stdint.h>
#include "app.h"
#include "gfx.h"
#include "input.h"
#include "random.h"
#include "theme.h"

#define COLS 12
#define ROWS 10
#define MINES 16
#define CELL 30
#define HEADER 44

static uint8_t mine[ROWS][COLS], state[ROWS][COLS];   // state: 0 закрыто, 1 открыто, 2 флаг
static int planted, opened, flags, result;            // result: 0 игра, 1 победа, 2 взрыв

static void new_game(void) {
    for (int y = 0; y < ROWS; y++)
        for (int x = 0; x < COLS; x++) mine[y][x] = state[y][x] = 0;
    planted = opened = flags = result = 0;
}

static int around(int x, int y) {
    int n = 0;
    for (int j = y - 1; j <= y + 1; j++)
        for (int i = x - 1; i <= x + 1; i++)
            if (i >= 0 && j >= 0 && i < COLS && j < ROWS) n += mine[j][i];
    return n;
}

// мины расставляются после первого щелчка, чтобы он был безопасным
static void plant(int sx, int sy) {
    for (int left = MINES; left;) {
        int x = random_below(COLS), y = random_below(ROWS);
        if (mine[y][x] || (x >= sx - 1 && x <= sx + 1 && y >= sy - 1 && y <= sy + 1)) continue;
        mine[y][x] = 1;
        left--;
    }
    planted = 1;
}

static void open_cell(int x, int y) {
    if (x < 0 || y < 0 || x >= COLS || y >= ROWS || state[y][x]) return;
    state[y][x] = 1;
    if (mine[y][x]) { result = 2; return; }
    opened++;
    if (around(x, y) == 0)
        for (int j = -1; j <= 1; j++)
            for (int i = -1; i <= 1; i++) open_cell(x + i, y + j);
}

static void click(int px, int py, int button) {
    if (py < HEADER) {                                // кнопка "Заново"
        if (px >= 120 && px < 240) new_game();
        return;
    }
    int x = px / CELL, y = (py - HEADER) / CELL;
    if (x >= COLS || y >= ROWS || result) return;
    if (button == 2) {
        if (state[y][x] == 0) { state[y][x] = 2; flags++; }
        else if (state[y][x] == 2) { state[y][x] = 0; flags--; }
        return;
    }
    if (state[y][x]) return;
    if (!planted) plant(x, y);
    open_cell(x, y);
    if (!result && opened == COLS * ROWS - MINES) result = 1;
}

static void key(int k) {
    if (k == 'n' || k == u'т') new_game();              // та же клавиша в обеих раскладках
}

static void draw(int ox, int oy) {
    static const uint32_t NUMBER[] = {0x0000C0, 0x007000, 0xC00000, 0x300070};
    char count[] = "Мин: 00";
    int left = MINES - flags;
    if (left < 0) left = 0;
    count[sizeof(count) - 3] = (char)('0' + left / 10);
    count[sizeof(count) - 2] = (char)('0' + left % 10);
    gfx_text(ox + 8, oy + 6, count, THEME_TEXT, FONT_BIG);
    gfx_bevel(ox + 120, oy + 4, 120, 34, 0);
    gfx_text_center(ox + 120, oy + 5, 120, "Заново", THEME_TEXT, FONT_BIG);
    if (result == 1) gfx_text(ox + 252, oy + 6, "Ура!", THEME_ACCENT, FONT_BOLD);
    if (result == 2) gfx_text(ox + 252, oy + 6, "Бабах!", 0xC00000, FONT_BOLD);

    for (int y = 0; y < ROWS; y++)
        for (int x = 0; x < COLS; x++) {
            int cx = ox + x * CELL, cy = oy + HEADER + y * CELL;
            int boom = result == 2 && mine[y][x];
            if (state[y][x] == 1 || boom) {
                gfx_fill(cx, cy, CELL, CELL, THEME_SHADOW);
                gfx_fill(cx + 1, cy + 1, CELL - 1, CELL - 1,
                         state[y][x] == 1 && mine[y][x] ? 0xE03030 : THEME_FACE);
                int n = around(x, y);
                if (boom) {
                    gfx_fill(cx + 10, cy + 8, 10, 14, THEME_BLACK);
                    gfx_fill(cx + 8, cy + 10, 14, 10, THEME_BLACK);
                } else if (n) {
                    char digit[] = {(char)('0' + n), 0};
                    gfx_text_center(cx, cy - 1, CELL, digit, NUMBER[n > 4 ? 3 : n - 1], FONT_BOLD);
                }
            } else {
                gfx_bevel(cx, cy, CELL, CELL, 0);
                if (state[y][x] == 2) {
                    gfx_fill(cx + 11, cy + 7, 11, 8, 0xD00000);
                    gfx_fill(cx + 10, cy + 7, 2, 17, THEME_BLACK);
                }
            }
        }
}

const app_t app_mines = {
    .title = "Сапёр", .width = COLS * CELL, .height = HEADER + ROWS * CELL,
    .start_x = 150, .start_y = 60,
    .open = new_game, .draw = draw, .click = click, .key = key,
};
