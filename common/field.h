// Поле ввода одной строки: имя, пароль
#pragma once

#define FIELD_SIZE 32                 // байт вместе с нулём

void field_key(char text[FIELD_SIZE], int key);
void field_draw(int x, int y, int width, const char *text, int focused, int secret);   // высота 28
