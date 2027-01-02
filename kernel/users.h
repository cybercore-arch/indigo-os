// Пользователи: имена, отпечатки паролей, личные папки и настройки
#pragma once
#include <stdint.h>
#include "field.h"
#include "theme.h"

#define MAX_USERS 6

void users_load(void);                     // после fs_mount
int users_count(void);
const char *users_name(int user);
int users_add(const char *name, const char *password);          // номер или -1
int users_login(int user, const char *password);                // 1 - пароль верный
void users_logout(void);
int users_current(void);                                        // -1 - никто не вошёл
uint32_t users_home(void);                                      // папка вошедшего
settings_t users_settings(void);
void users_set_settings(settings_t settings);
int users_set_password(const char *old, const char *new);
