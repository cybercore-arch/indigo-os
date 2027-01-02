// Сообщение о сломавшейся программе поверх рабочего стола
#pragma once

void notice_crash(const char *program);
void notice_draw(void);
int notice_click(void);               // 1, если сообщение было и теперь закрыто
