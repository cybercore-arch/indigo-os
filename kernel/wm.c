#include <stddef.h>
#include "gfx.h"
#include "proc.h"
#include "theme.h"
#include "wm.h"

#define BORDER 4
#define TITLE_H 30
#define TASK_W 150

static struct { int x, y, open, minimized, placed; } win[APP_COUNT];
static int order[APP_COUNT], count;             // снизу вверх, только открытые
static int taskbar_x, task_w = TASK_W;

typedef enum { GRAB_NONE, GRAB_TITLE, GRAB_CONTENT } grab_t;
static grab_t grab;
static int grab_id, grab_dx, grab_dy;

static int outer_w(int id) { return proc_get(id)->width + 2 * BORDER; }
static int outer_h(int id) { return proc_get(id)->height + TITLE_H + 2 * BORDER; }

static int inside(int px, int py, int x, int y, int w, int h) {
    return px >= x && px < x + w && py >= y && py < y + h;
}

static int focused(void) {                      // верхнее видимое окно или -1
    for (int i = count - 1; i >= 0; i--)
        if (!win[order[i]].minimized) return order[i];
    return -1;
}

static void unlink(int id) {
    int n = 0;
    for (int i = 0; i < count; i++)
        if (order[i] != id) order[n++] = order[i];
    count = n;
}

void wm_raise(app_id id) {
    if (!win[id].open) return;
    unlink(id);
    order[count++] = id;
    win[id].minimized = 0;
}

void wm_add(app_id id, int x, int y) {
    if (!win[id].placed) {                      // в следующий раз откроется там же
        win[id].x = x;
        win[id].y = y;
        win[id].placed = 1;
    }
    win[id].open = 1;
    wm_raise(id);
}

void wm_remove(app_id id) {
    unlink(id);
    win[id].open = 0;
    if (grab_id == (int)id) grab = GRAB_NONE;
}

void wm_reset(void) {
    for (int id = 0; id < APP_COUNT; id++) win[id].placed = 0;
}

void wm_open(app_id id) {
    proc_start(id);
    wm_raise(id);
}

icon_id wm_icon(app_id id) {
    static const icon_id ICON[APP_COUNT] = {ICON_MINES, ICON_PAINT, ICON_NOTES, ICON_ABOUT, ICON_FOLDER,
                                           ICON_SETTINGS};
    return ICON[id];
}

// кнопки заголовка: рисуются чуть меньше области, по которой можно щёлкнуть
static void draw_button(int x, int y, int close) {
    gfx_bevel(x + 2, y + 3, 20, 18, 0);
    if (!close) { gfx_fill(x + 7, y + 15, 8, 2, THEME_BLACK); return; }
    for (int i = 0; i < 8; i++) {                   // крестик
        gfx_fill(x + 8 + i, y + 8 + i, 2, 1, THEME_BLACK);
        gfx_fill(x + 15 - i, y + 8 + i, 2, 1, THEME_BLACK);
    }
}

void wm_draw_windows(void) {
    int top = focused();
    for (int i = 0; i < count; i++) {
        int id = order[i];
        if (win[id].minimized) continue;
        const proc_t *p = proc_get(id);
        int x = win[id].x, y = win[id].y, w = outer_w(id);
        gfx_bevel(x, y, w, outer_h(id), 0);
        gfx_gradient(x + BORDER, y + BORDER, w - 2 * BORDER, TITLE_H - 2,
                     id == top ? theme->accent : THEME_SHADOW, id == top ? theme->accent2 : THEME_FACE);
        gfx_icon(x + 10, y + 10, wm_icon(id), 16);
        gfx_text(x + 32, y + 2, p->title, THEME_LIGHT, FONT_BOLD);
        draw_button(x + w - 56, y + 6, 0);
        draw_button(x + w - 30, y + 6, 1);
        gfx_blit(x + BORDER, y + BORDER + TITLE_H, p->width, p->height, p->surface);
    }
}

// кнопки на панели идут в постоянном порядке, а не по глубине окон;
// чем их больше, тем они уже
void wm_draw_taskbar(int x, int room) {
    taskbar_x = x;
    task_w = count && room / count - 4 < TASK_W ? room / count - 4 : TASK_W;
    int top = focused(), h = gfx_height();
    for (int id = 0; id < APP_COUNT; id++) {
        if (!win[id].open) continue;
        gfx_bevel(x, h - 35, task_w, 31, id == top);
        gfx_icon(x + 6, h - 27, wm_icon(id), 16);
        gfx_text(x + 26, h - 27, proc_get(id)->title, THEME_TEXT, FONT_SMALL);
        x += task_w + 4;
    }
}

static int taskbar_click(int px, int py) {
    int x = taskbar_x, h = gfx_height();
    for (int id = 0; id < APP_COUNT; id++) {
        if (!win[id].open) continue;
        if (inside(px, py, x, h - 35, task_w, 31)) {
            if (id == focused()) win[id].minimized = 1;
            else wm_raise(id);
            return 1;
        }
        x += task_w + 4;
    }
    return 0;
}

static void send_mouse(int id, int type, int px, int py, int button) {
    proc_send(id, (app_event_t){.type = type, .button = button,
                                .x = px - win[id].x - BORDER,
                                .y = py - win[id].y - BORDER - TITLE_H});
}

int wm_mouse_down(int px, int py, int button) {
    if (button == 1 && taskbar_click(px, py)) return 1;
    for (int i = count - 1; i >= 0; i--) {
        int id = order[i], x = win[id].x, y = win[id].y, w = outer_w(id);
        if (win[id].minimized || !inside(px, py, x, y, w, outer_h(id))) continue;
        wm_raise(id);
        if (button == 1 && inside(px, py, x + w - 30, y + 6, 24, 24)) proc_kill(id);
        else if (button == 1 && inside(px, py, x + w - 56, y + 6, 24, 24)) win[id].minimized = 1;
        else if (button == 1 && py < y + BORDER + TITLE_H) {
            grab = GRAB_TITLE;
            grab_id = id;
            grab_dx = px - x;
            grab_dy = py - y;
        } else if (inside(px, py, x + BORDER, y + BORDER + TITLE_H, w - 2 * BORDER,
                          proc_get(id)->height)) {
            if (button == 1) { grab = GRAB_CONTENT; grab_id = id; }
            send_mouse(id, APP_CLICK, px, py, button);
        }
        return 1;
    }
    return 0;
}

void wm_mouse_drag(int px, int py) {
    if (grab == GRAB_TITLE) {
        int x = px - grab_dx, y = py - grab_dy;
        // заголовок всегда должен оставаться под рукой
        if (x < 60 - outer_w(grab_id)) x = 60 - outer_w(grab_id);
        if (x > gfx_width() - 60) x = gfx_width() - 60;
        if (y < 0) y = 0;
        if (y > gfx_height() - 40 - TITLE_H) y = gfx_height() - 40 - TITLE_H;
        win[grab_id].x = x;
        win[grab_id].y = y;
    } else if (grab == GRAB_CONTENT) {
        send_mouse(grab_id, APP_DRAG, px, py, 1);
    }
}

void wm_mouse_up(void) { grab = GRAB_NONE; }

void wm_key(int key) {
    int id = focused();
    if (id >= 0) proc_send(id, (app_event_t){.type = APP_KEY, .key = key});
}
