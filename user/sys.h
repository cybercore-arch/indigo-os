// Обращения к ядру. Файловые функции объявлены в fs.h.
#pragma once
#include <stdint.h>
#include "abi.h"

uint64_t sys_call(uint64_t number, uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e);
void sys_launch(app_id id, uint32_t file);      // открыть файл в другой программе
uint32_t sys_current_dir(void);                 // туда сохраняются новые файлы
void sys_set_dir(uint32_t dir);
void sys_panic_test(void);
