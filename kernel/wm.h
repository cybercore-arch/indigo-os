// Оконный менеджер: порядок окон, перетаскивание, сворачивание, панель задач
#pragma once

typedef enum { WIN_MINES, WIN_PAINT, WIN_NOTES, WIN_ABOUT, WIN_FILES, WIN_COUNT } win_id;

void wm_open(win_id id);                        // открыть или вытащить наверх
void wm_draw_windows(void);
void wm_draw_taskbar(int x);                    // кнопки окон начиная с x
int wm_mouse_down(int x, int y, int button);    // 1, если щелчок попал в окно или его кнопку
void wm_mouse_drag(int x, int y);
void wm_mouse_up(void);
void wm_key(int key);
