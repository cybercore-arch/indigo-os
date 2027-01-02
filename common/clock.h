// Часы компьютера (CMOS RTC): дата и время, упакованные в одно число
#pragma once
#include <stdint.h>

uint32_t clock_now(void);
// поля числа: год с 2000-го, месяц, день, час, минута, секунда
#define CLOCK_MONTH(t)  ((t) >> 22 & 15)
#define CLOCK_DAY(t)    ((t) >> 17 & 31)
#define CLOCK_HOUR(t)   ((t) >> 12 & 31)
#define CLOCK_MINUTE(t) ((t) >> 6 & 63)
