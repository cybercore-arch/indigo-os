// Раскладки клавиатуры: английская и русская (ЙЦУКЕН)
#pragma once
#include <stdint.h>

void layout_toggle(void);
int layout_is_russian(void);
// символ Unicode для кода клавиши (набор 1) или 0, если клавиша не печатает
int layout_char(uint8_t scancode, int shift);
