// Обращения к ядру. Файловые функции объявлены в fs.h.
#pragma once
#include <stdint.h>
#include "abi.h"
#include "theme.h"

uint64_t sys_call(uint64_t number, uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e);
void sys_launch(app_id id, uint32_t file);      // открыть файл в другой программе
uint32_t sys_current_dir(void);                 // туда сохраняются новые файлы
void sys_set_dir(uint32_t dir);
void sys_panic_test(void);
settings_t sys_settings(void);
void sys_set_settings(settings_t settings);
int sys_add_user(const char *name, const char *password);
int sys_set_password(const char *old, const char *new);
void sys_user_name(char name[32]);
uint32_t sys_time(void);                        // см. clock.h
void sys_exit(void);
