#include <stddef.h>
#include "gfx.h"
#include "hotkeys.h"
#include "input.h"
#include "theme.h"
#include "wm.h"

// номера клавиш не зависят от раскладки
enum {
    K_1 = 0x02, K_4 = 0x05, K_Q = 0x10, K_E = 0x12, K_I = 0x17, K_P = 0x19, K_ENTER = 0x1C,
    K_S = 0x1F, K_D = 0x20, K_F = 0x21, K_H = 0x23, K_B = 0x30, K_M = 0x32, K_SLASH = 0x35,
    K_SPACE = 0x39,
    K_UP = HOTKEY_EXTENDED | 0x48, K_LEFT = HOTKEY_EXTENDED | 0x4B,
    K_RIGHT = HOTKEY_EXTENDED | 0x4D, K_DOWN = HOTKEY_EXTENDED | 0x50,
};

static const struct { int key; app_id app; } LAUNCH[] = {
    {K_ENTER, APP_TERMINAL}, {K_E, APP_FILES}, {K_B, APP_NOTES}, {K_P, APP_PAINT},
    {K_M, APP_MINES}, {K_S, APP_SETTINGS}, {K_I, APP_ABOUT},
};

hotkey_action hotkey_press(int key, int shift) {
    for (size_t i = 0; i < sizeof(LAUNCH) / sizeof(LAUNCH[0]); i++)
        if (LAUNCH[i].key == key && !shift) { wm_open(LAUNCH[i].app); return HOTKEY_DONE; }

    if (key >= K_1 && key <= K_4) {
        if (shift) wm_move(key - K_1);
        else wm_workspace(key - K_1);
    }
    if (key == K_Q) wm_close();
    if (key == K_F) wm_fullscreen();
    if (key == K_SPACE) wm_promote();
    if (key == K_LEFT) wm_focus(WM_LEFT);
    if (key == K_RIGHT) wm_focus(WM_RIGHT);
    if (key == K_UP) wm_focus(WM_UP);
    if (key == K_DOWN) wm_focus(WM_DOWN);
    if (key == K_D) return HOTKEY_MENU;
    if (key == K_H || key == K_SLASH) return HOTKEY_HELP;
    if (key == K_E && shift) return HOTKEY_LOGOUT;
    return HOTKEY_DONE;
}

static const char *HELP[][2] = {
    {"Win + Enter", "консоль"},
    {"Win + E / B / P", "проводник, блокнот, Paint"},
    {"Win + M / S / I", "сапёр, настройки, о системе"},
    {"Win + Q", "закрыть окно"},
    {"Win + стрелки", "выбрать другое окно"},
    {"Win + пробел", "сделать окно главным"},
    {"Win + F", "на весь экран и обратно"},
    {"Win + 1..4", "другой рабочий стол"},
    {"Win + Shift + 1..4", "перенести окно на стол"},
    {"Win + D", "меню"},
    {"Win + H", "эта подсказка"},
    {"Win + Shift + E", "сменить пользователя"},
    {"Alt + Shift", "русский / английский"},
};

void hotkeys_draw_help(void) {
    int rows = (int)(sizeof(HELP) / sizeof(HELP[0]));
    int w = 520, h = 52 + rows * 22;
    int x = (gfx_width() - w) / 2, y = (gfx_height() - WM_PANEL - h) / 2;
    gfx_bevel(x, y, w, h, 0);
    gfx_gradient(x + 4, y + 4, w - 8, 28, theme->accent, theme->accent2);
    gfx_text(x + 12, y + 2, "Горячие клавиши", THEME_LIGHT, FONT_BOLD);
    for (int i = 0; i < rows; i++) {
        gfx_text(x + 20, y + 40 + i * 22, HELP[i][0], theme->accent, FONT_SMALL);
        gfx_text(x + 220, y + 40 + i * 22, HELP[i][1], THEME_TEXT, FONT_SMALL);
    }
}
