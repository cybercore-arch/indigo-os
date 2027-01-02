// Что должна уметь программа. Размер окна решает оконный менеджер: gfx_width/gfx_height.
// Координаты - внутри окна. Цикл событий в runtime.c.
#pragma once
#include <stdint.h>
#include "abi.h"

typedef struct {
    const char *title;
    int width, height;                          // сколько места нужно содержимому
    int fill;                                   // 1: занимает всё окно, иначе ставится по центру
    void (*open)(void);                         // вызывается при запуске
    void (*draw)(int x, int y);                 // x, y - левый верхний угол содержимого
    void (*click)(int x, int y, int button);    // button: 1 левая, 2 правая
    void (*drag)(int x, int y);                 // движение с зажатой левой кнопкой
    void (*key)(int key);
    void (*open_file)(uint32_t uid);
} app_t;

extern const app_t app;                         // определяет каждая программа
