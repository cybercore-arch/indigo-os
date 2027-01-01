#include <stddef.h>
#include "app.h"
#include "gfx.h"
#include "theme.h"
#include "wm.h"

#define BORDER 4
#define TITLE_H 30
#define TASK_W 150

static const app_t *const APPS[WIN_COUNT] = {&app_mines, &app_paint, &app_notes, &app_about, &app_files};

static struct { int x, y, open, minimized, placed; } win[WIN_COUNT];
static int order[WIN_COUNT], count;             // снизу вверх, только открытые
static int taskbar_x;

typedef enum { GRAB_NONE, GRAB_TITLE, GRAB_CONTENT } grab_t;
static grab_t grab;
static int grab_dx, grab_dy;

static int outer_w(int id) { return APPS[id]->width + 2 * BORDER; }
static int outer_h(int id) { return APPS[id]->height + TITLE_H + 2 * BORDER; }

static int inside(int px, int py, int x, int y, int w, int h) {
    return px >= x && px < x + w && py >= y && py < y + h;
}

static int focused(void) {                      // верхнее видимое окно или -1
    for (int i = count - 1; i >= 0; i--)
        if (!win[order[i]].minimized) return order[i];
    return -1;
}

static void raise(int id) {
    int n = 0;
    for (int i = 0; i < count; i++)
        if (order[i] != id) order[n++] = order[i];
    order[n] = id;
}

static void close_window(int id) {
    int n = 0;
    for (int i = 0; i < count; i++)
        if (order[i] != id) order[n++] = order[i];
    count = n;
    win[id].open = 0;
}

void wm_open(win_id id) {
    if (!win[id].open) {
        if (!win[id].placed) {
            win[id].x = APPS[id]->start_x;
            win[id].y = APPS[id]->start_y;
            win[id].placed = 1;
        }
        win[id].open = 1;
        order[count++] = id;
        if (APPS[id]->open) APPS[id]->open();
    }
    win[id].minimized = 0;
    raise(id);
}

static void draw_button(int x, int y, const char *label) {
    gfx_bevel(x, y, 24, 24, 0);
    gfx_text_center(x, y + 3, 24, label, THEME_TEXT, FONT_SMALL);
}

void wm_draw_windows(void) {
    int top = focused();
    for (int i = 0; i < count; i++) {
        int id = order[i];
        if (win[id].minimized) continue;
        int x = win[id].x, y = win[id].y, w = outer_w(id);
        gfx_bevel(x, y, w, outer_h(id), 0);
        gfx_fill(x + BORDER, y + BORDER, w - 2 * BORDER, TITLE_H - 2, id == top ? THEME_ACCENT : THEME_SHADOW);
        gfx_text(x + 12, y + 2, APPS[id]->title, THEME_LIGHT, FONT_BOLD);
        draw_button(x + w - 56, y + 6, "_");
        draw_button(x + w - 30, y + 6, "x");
        APPS[id]->draw(x + BORDER, y + BORDER + TITLE_H);
    }
}

// кнопки на панели идут в постоянном порядке, а не по глубине окон
void wm_draw_taskbar(int x) {
    taskbar_x = x;
    int top = focused(), h = gfx_height();
    for (int id = 0; id < WIN_COUNT; id++) {
        if (!win[id].open) continue;
        gfx_bevel(x, h - 35, TASK_W, 31, id == top);
        gfx_text(x + 8, h - 28, APPS[id]->title, THEME_TEXT, FONT_SMALL);
        x += TASK_W + 4;
    }
}

static int taskbar_click(int px, int py) {
    int x = taskbar_x, h = gfx_height();
    for (int id = 0; id < WIN_COUNT; id++) {
        if (!win[id].open) continue;
        if (inside(px, py, x, h - 35, TASK_W, 31)) {
            if (id == focused()) win[id].minimized = 1;
            else wm_open(id);
            return 1;
        }
        x += TASK_W + 4;
    }
    return 0;
}

int wm_mouse_down(int px, int py, int button) {
    if (button == 1 && taskbar_click(px, py)) return 1;
    for (int i = count - 1; i >= 0; i--) {
        int id = order[i], x = win[id].x, y = win[id].y, w = outer_w(id);
        if (win[id].minimized || !inside(px, py, x, y, w, outer_h(id))) continue;
        raise(id);
        int cx = px - x - BORDER, cy = py - y - BORDER - TITLE_H;
        if (button == 1 && inside(px, py, x + w - 30, y + 6, 24, 24)) close_window(id);
        else if (button == 1 && inside(px, py, x + w - 56, y + 6, 24, 24)) win[id].minimized = 1;
        else if (button == 1 && py < y + BORDER + TITLE_H) {
            grab = GRAB_TITLE;
            grab_dx = px - x;
            grab_dy = py - y;
        } else if (cx >= 0 && cy >= 0 && cx < APPS[id]->width && cy < APPS[id]->height) {
            if (button == 1) grab = GRAB_CONTENT;
            if (APPS[id]->click) APPS[id]->click(cx, cy, button);
        }
        return 1;
    }
    return 0;
}

void wm_mouse_drag(int px, int py) {
    int id = focused();
    if (id < 0) return;
    if (grab == GRAB_TITLE) {
        int x = px - grab_dx, y = py - grab_dy;
        // заголовок всегда должен оставаться под рукой
        if (x < 60 - outer_w(id)) x = 60 - outer_w(id);
        if (x > gfx_width() - 60) x = gfx_width() - 60;
        if (y < 0) y = 0;
        if (y > gfx_height() - 40 - TITLE_H) y = gfx_height() - 40 - TITLE_H;
        win[id].x = x;
        win[id].y = y;
    } else if (grab == GRAB_CONTENT && APPS[id]->drag) {
        APPS[id]->drag(px - win[id].x - BORDER, py - win[id].y - BORDER - TITLE_H);
    }
}

void wm_mouse_up(void) { grab = GRAB_NONE; }

void wm_key(int key) {
    int id = focused();
    if (id >= 0 && APPS[id]->key) APPS[id]->key(key);
}
