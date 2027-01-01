// Стрелка мыши: X - чёрный контур, O - белая заливка
#include "gfx.h"
#include "screens.h"
#include "theme.h"

static const char *ARROW[] = {
    "X...........", "XX..........", "XOX.........", "XOOX........",
    "XOOOX.......", "XOOOOX......", "XOOOOOX.....", "XOOOOOOX....",
    "XOOOOOOOX...", "XOOOOOOOOX..", "XOOOOOXXXXX.", "XOOXOOX.....",
    "XOX.XOOX....", "XX..XOOX....", "X....XOOX...", ".....XOOX...",
    "......XX....",
};

void cursor_draw(int x, int y) {
    for (int row = 0; row < 17; row++)
        for (int col = 0; col < 12; col++) {
            char c = ARROW[row][col];
            if (c != '.') gfx_fill(x + col, y + row, 1, 1, c == 'X' ? THEME_BLACK : THEME_LIGHT);
        }
}
