// Экран ошибки: вместо тихого зависания объясняем, что случилось
#pragma once
#include "interrupts.h"

_Noreturn void panic(const frame_t *frame);
void panic_test(void);                // нарочно вызывает ошибку, чтобы показать экран
