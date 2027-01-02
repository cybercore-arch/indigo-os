// Сеанс: вход, выход и настройки вошедшего пользователя
#pragma once
#include "theme.h"

void session_start(void);                  // после удачного входа
void session_end(void);                    // закрыть всё и вернуться к входу
settings_t session_settings(void);
void session_set(settings_t settings);     // применить, сохранить и сообщить программам
