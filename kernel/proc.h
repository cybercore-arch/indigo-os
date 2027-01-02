// Задачи и планировщик. Задачи: рабочий стол (часть ядра), простой и программы.
// Программы не мешают друг другу: у каждой своя память и свой стек.
#pragma once
#include <stdint.h>
#include "abi.h"
#include "interrupts.h"

#define QUEUE_SIZE 128
#define SURFACE_PAGES ((WINDOW_MAX_W * WINDOW_MAX_H * 4 + 4095) / 4096)

typedef struct {
    int running;
    int blocked;                      // ждёт события
    uint64_t *space;                  // её память
    frame_t *frame;                   // где сохранены регистры
    char title[TITLE_BYTES];
    uint32_t *surface;                // картинка окна, NULL - окна ещё нет
    int shown_w, shown_h;             // размер картинки
    app_event_t queue[QUEUE_SIZE];
    unsigned head, tail;
} proc_t;

void proc_init(void);                 // после этого работает планировщик
proc_t *proc_get(app_id id);
proc_t *proc_current(void);           // программа, сделавшая вызов
app_id proc_current_id(void);
int proc_start(app_id id);            // 1, если работает
void proc_kill(app_id id);
void proc_send(app_id id, app_event_t event);
void proc_wake_desktop(void);         // есть что нарисовать или разобрать
void proc_sleep_desktop(void);        // вызывать при выключенных прерываниях
int proc_take_redraw(void);           // программы что-то изменили?
void proc_changed(void);
frame_t *proc_schedule(frame_t *current_frame);
