// Экран входа. Рисует и проверяет ядро: программы пароль не видят.
#pragma once

void login_reset(void);
int login_needed(void);                    // есть диск и никто не вошёл
void login_draw(void);
void login_click(int x, int y);
void login_key(int key);
