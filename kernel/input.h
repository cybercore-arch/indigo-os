// Клавиатура и мышь (контроллер PS/2). Пока без прерываний: опрашиваем в цикле.
#pragma once

typedef enum { EVENT_NONE, EVENT_KEY, EVENT_MOUSE } event_type;

// Клавиши без буквы получают номера выше обычных символов
enum { KEY_ENTER = '\n', KEY_BACKSPACE = '\b', KEY_ESC = 27, KEY_UP = 256, KEY_DOWN, KEY_WIN, KEY_LAYOUT };

typedef struct {
    event_type type;
    int key;                 // для EVENT_KEY: символ Unicode или KEY_*
    int dx, dy;              // для EVENT_MOUSE: смещение (вниз = плюс)
    int left, right;         // нажаты ли кнопки мыши
} event_t;

void input_init(void);
event_t input_poll(void);    // EVENT_NONE, если нового ничего нет
