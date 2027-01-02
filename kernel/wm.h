// Плиточный оконный менеджер: окна сами делят экран, как в WM на Linux.
// Рабочих столов несколько, на каждом до трёх окон: главное слева, остальные справа.
// Сами окна рисуют программы, здесь только рамки и расстановка.
#pragma once
#include "abi.h"
#include "gfx.h"

#define WM_WORKSPACES 4
#define WM_PANEL 40                             // высота панели внизу

typedef enum { WM_LEFT, WM_RIGHT, WM_UP, WM_DOWN } wm_side;

icon_id wm_icon(app_id id);
void wm_reset(void);                            // закрыты все окна, вернуться на первый стол
void wm_open(app_id id);                        // запустить программу или перейти к ней
void wm_add(app_id id);                         // программа создала окно
void wm_remove(app_id id);
void wm_raise(app_id id);                       // перейти к окну и выбрать его

void wm_close(void);                            // всё ниже - про выбранное окно
void wm_focus(wm_side side);
void wm_promote(void);                          // поменять местами с главным
void wm_fullscreen(void);
void wm_workspace(int number);                  // показать другой стол
void wm_move(int number);                       // перенести окно на другой стол

int wm_empty(void);                             // на этом столе нет окон
void wm_draw_windows(void);
void wm_draw_taskbar(int x, int room);          // номера столов и окна текущего
int wm_mouse_down(int x, int y, int button);    // 1, если щелчок попал в окно или на панель
void wm_mouse_drag(int x, int y);
void wm_mouse_up(void);
void wm_key(int key);
