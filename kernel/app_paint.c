// Paint: кисть трёх размеров, заливка, 8 цветов, сохранение на диск
#include <stddef.h>
#include <stdint.h>
#include "app.h"
#include "fs.h"
#include "gfx.h"
#include "theme.h"
#include "ui.h"
#include "wm.h"

#define CW 520
#define CH 340
#define BAR 80
#define WHITE 1

static const uint32_t PALETTE[8] = {0x000000, 0xFFFFFF, 0xD81E1E, 0x1E9E3C,
                                    0x2050D8, 0xFFD21E, 0x4B00BE, 0xFF7A1E};
#define HEAD 4                        // "IPIC" в начале файла

static uint8_t picture[HEAD + CH * CW];                       // как лежит в файле
static uint8_t (*const canvas)[CW] = (void *)(picture + HEAD);
static uint32_t file;                                         // 0 - ещё не сохраняли
static const char *message = "";
static int color, size = 1, filling, last_x, last_y, drawing;

static void clear(void) {
    for (int y = 0; y < CH; y++)
        for (int x = 0; x < CW; x++) canvas[y][x] = WHITE;
}

static void open(void) {
    clear();
    file = 0;
    message = "";
    color = 0;
    size = 1;
    filling = 0;
}

static void dot(int cx, int cy) {
    int r = size == 0 ? 1 : size == 1 ? 4 : 10;
    for (int y = cy - r; y <= cy + r; y++)
        for (int x = cx - r; x <= cx + r; x++)
            if (x >= 0 && y >= 0 && x < CW && y < CH
                && (x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r)
                canvas[y][x] = (uint8_t)color;
}

// мышь двигается рывками, поэтому соединяем точки линией
static void line(int x0, int y0, int x1, int y1) {
    int dx = x1 - x0, dy = y1 - y0;
    int steps = dx < 0 ? -dx : dx;
    int other = dy < 0 ? -dy : dy;
    if (other > steps) steps = other;
    if (!steps) { dot(x0, y0); return; }
    for (int i = 0; i <= steps; i++) dot(x0 + dx * i / steps, y0 + dy * i / steps);
}

static void fill(int x, int y) {
    static uint32_t stack[CW * CH];
    uint8_t from = canvas[y][x];
    if (from == color) return;
    int top = 0;
    canvas[y][x] = (uint8_t)color;
    stack[top++] = (uint32_t)(y * CW + x);
    while (top) {
        int p = (int)stack[--top], px = p % CW, py = p / CW;
        const int nx[4] = {px - 1, px + 1, px, px}, ny[4] = {py, py, py - 1, py + 1};
        for (int i = 0; i < 4; i++)
            if (nx[i] >= 0 && ny[i] >= 0 && nx[i] < CW && ny[i] < CH && canvas[ny[i]][nx[i]] == from) {
                canvas[ny[i]][nx[i]] = (uint8_t)color;
                stack[top++] = (uint32_t)(ny[i] * CW + nx[i]);
            }
    }
}

int paint_is_picture(uint32_t uid) {
    char head[HEAD];
    return fs_read(uid, head, HEAD) == HEAD
        && head[0] == 'I' && head[1] == 'P' && head[2] == 'I' && head[3] == 'C';
}

void paint_open_file(uint32_t uid) {
    wm_open(WIN_PAINT);
    clear();
    file = uid;
    message = "";
    if (fs_read(uid, picture, sizeof(picture)) != (int)sizeof(picture)) {
        clear();
        file = 0;
        message = "Не получилось открыть";
        return;
    }
    for (int y = 0; y < CH; y++)
        for (int x = 0; x < CW; x++) canvas[y][x] &= 7;        // только цвета из палитры
}

static void save(void) {
    if (fs_state() != FS_OK) { message = "Нет диска, сохранить некуда"; return; }
    if (!fs_get(file)) {
        char name[FS_NAME];
        uint32_t dir = files_current_dir();
        fs_free_name(dir, "Рисунок", ".pic", name);
        file = fs_create(dir, name, FS_FILE);
    }
    for (int i = 0; i < HEAD; i++) picture[i] = (uint8_t)"IPIC"[i];
    message = file && fs_write(file, picture, sizeof(picture)) ? "Сохранено" : "Не получилось сохранить";
}

// панель: 8 цветов по 30 точек, 3 кисти, "Залить", "Очистить"
static void click(int x, int y, int button) {
    (void)button;
    drawing = 0;
    message = "";
    if (y < BAR) {
        if (ui_hit(x, y, 4, 44, 80)) { clear(); file = 0; return; }
        if (ui_hit(x, y, 90, 44, 110)) { save(); return; }
        if (y >= 40) return;
        if (x >= 4 && x < 4 + 8 * 30) color = (x - 4) / 30;
        else if (x >= 252 && x < 348) { size = (x - 252) / 32; filling = 0; }
        else if (x >= 356 && x < 424) filling = !filling;
        else if (x >= 430 && x < 516) clear();
        return;
    }
    if (button != 1) return;
    y -= BAR;
    if (filling) { fill(x, y); return; }
    dot(x, y);
    last_x = x;
    last_y = y;
    drawing = 1;
}

static void drag(int x, int y) {
    if (!drawing) return;
    y -= BAR;
    line(last_x, last_y, x, y);
    last_x = x;
    last_y = y;
}

static void draw(int ox, int oy) {
    for (int i = 0; i < 8; i++) {
        gfx_bevel(ox + 4 + i * 30, oy + 8, 28, 28, i == color);
        gfx_fill(ox + 10 + i * 30, oy + 14, 16, 16, PALETTE[i]);
    }
    for (int i = 0; i < 3; i++) {
        int dot_size = 4 + i * 6;
        gfx_bevel(ox + 252 + i * 32, oy + 8, 30, 28, !filling && i == size);
        gfx_fill(ox + 267 + i * 32 - dot_size / 2, oy + 22 - dot_size / 2, dot_size, dot_size, THEME_BLACK);
    }
    gfx_bevel(ox + 356, oy + 8, 68, 28, filling);
    gfx_text_center(ox + 356, oy + 13, 68, "Залить", THEME_TEXT, FONT_SMALL);
    gfx_bevel(ox + 430, oy + 8, 86, 28, 0);
    gfx_text_center(ox + 430, oy + 13, 86, "Очистить", THEME_TEXT, FONT_SMALL);

    ui_button(ox + 4, oy + 44, 80, "Новый", 0);
    ui_button(ox + 90, oy + 44, 110, "Сохранить", 0);
    const fs_entry_t *e = fs_get(file);
    gfx_text(ox + 212, oy + 49, *message ? message : e ? e->name : "Без названия", THEME_SHADOW, FONT_SMALL);

    for (int y = 0; y < CH; y++)
        for (int x = 0; x < CW;) {                    // отрезками одного цвета быстрее
            int end = x + 1;
            while (end < CW && canvas[y][end] == canvas[y][x]) end++;
            gfx_fill(ox + x, oy + BAR + y, end - x, 1, PALETTE[canvas[y][x]]);
            x = end;
        }
}

const app_t app_paint = {
    .title = "Paint", .width = CW, .height = BAR + CH,
    .start_x = 300, .start_y = 80,
    .open = open, .draw = draw, .click = click, .drag = drag,
};
