#pragma once
#include "input.h"

void boot_screen_draw(int percent);

void desktop_init(void);
int desktop_tick(void);                  // 1, если пора обновить часы
int desktop_handle(const event_t *event);   // 1, если экран нужно перерисовать
void desktop_draw(void);

void cursor_draw(int x, int y);
