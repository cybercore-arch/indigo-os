// Общие элементы интерфейса для окон
#pragma once

void ui_button(int x, int y, int width, const char *label, int pressed);   // высота 28
int ui_hit(int px, int py, int x, int y, int width);                       // попали по кнопке?
