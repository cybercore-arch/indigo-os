// Программы лежат внутри образа ядра как отдельные ELF-файлы
#pragma once
#include <stdint.h>
#include "abi.h"

extern const uint8_t *const PROGRAMS[APP_COUNT];
