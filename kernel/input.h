// Клавиатура и мышь (контроллер PS/2). Работает по прерываниям.
#pragma once
#include "keys.h"

typedef enum { EVENT_NONE, EVENT_KEY, EVENT_MOUSE } event_type;

typedef struct {
    event_type type;
    int key;                 // для EVENT_KEY: символ Unicode или KEY_*
    int dx, dy;              // для EVENT_MOUSE: смещение (вниз = плюс)
    int left, right;         // нажаты ли кнопки мыши
} event_t;

void input_init(void);       // вызывать при выключенных прерываниях
int input_pending(void);     // есть ли что разбирать
event_t input_poll(void);    // EVENT_NONE, если нового ничего нет
