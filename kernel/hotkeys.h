// Горячие клавиши: всё, что нажимается вместе с Super (клавиша Win)
#pragma once

// что должен сделать рабочий стол сам; остальное выполняется внутри
typedef enum { HOTKEY_DONE, HOTKEY_MENU, HOTKEY_HELP, HOTKEY_LOGOUT } hotkey_action;

hotkey_action hotkey_press(int key, int shift);   // key - номер клавиши, см. input.h
void hotkeys_draw_help(void);                     // окошко со списком клавиш
