// Журнал в последовательный порт COM1: виден в эмуляторе, помогает искать ошибки
#pragma once
#include <stdint.h>

void log_init(void);
void log_text(const char *s);
void log_hex(const char *label, uint64_t value);
