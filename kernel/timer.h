// Таймер: прерывание 100 раз в секунду
#pragma once
#include <stdint.h>

void timer_init(void);
void timer_wait_ms(uint32_t ms);      // прерывания должны быть включены
