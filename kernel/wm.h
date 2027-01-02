// Оконный менеджер: порядок окон, перетаскивание, сворачивание, панель задач.
// Сами окна рисуют программы, здесь только рамки и расстановка.
#pragma once
#include "abi.h"
#include "gfx.h"

icon_id wm_icon(app_id id);
void wm_reset(void);                            // забыть, где стояли окна
void wm_open(app_id id);                        // запустить программу или вытащить наверх
void wm_add(app_id id, int x, int y);           // программа создала окно
void wm_remove(app_id id);
void wm_raise(app_id id);
void wm_draw_windows(void);
void wm_draw_taskbar(int x, int room);          // кнопки окон: откуда и сколько места
int wm_mouse_down(int x, int y, int button);    // 1, если щелчок попал в окно или его кнопку
void wm_mouse_drag(int x, int y);
void wm_mouse_up(void);
void wm_key(int key);
