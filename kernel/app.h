// Что должна уметь программа, чтобы жить в окне. Координаты - внутри окна.
#pragma once
#include <stdint.h>

typedef struct {
    const char *title;
    int width, height;                          // размер содержимого
    int start_x, start_y;                       // где окно появляется впервые
    void (*open)(void);                         // вызывается при открытии
    void (*draw)(int x, int y);                 // x, y - левый верхний угол содержимого
    void (*click)(int x, int y, int button);    // button: 1 левая, 2 правая
    void (*drag)(int x, int y);                 // движение с зажатой левой кнопкой
    void (*key)(int key);
} app_t;

extern const app_t app_mines, app_paint, app_notes, app_about, app_files;

// связь между программами: Проводник открывает файлы в Блокноте и Paint
uint32_t files_current_dir(void);       // туда сохраняются новые файлы
void notes_open_file(uint32_t uid);
int paint_is_picture(uint32_t uid);
void paint_open_file(uint32_t uid);
