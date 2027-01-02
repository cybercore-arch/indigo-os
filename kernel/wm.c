#include <stddef.h>
#include "gfx.h"
#include "proc.h"
#include "theme.h"
#include "wm.h"

#define GAP 4                                   // зазор между плитками
#define BORDER 2
#define TITLE_H 24
#define TILES 3
#define SPACE_W 28                              // кнопка стола на панели
#define TASK_W 150

typedef struct {
    app_id ids[TILES];                          // первое окно - главное
    int count, focus, full;
} space_t;

typedef struct { int x, y, w, h; } rect_t;

static space_t spaces[WM_WORKSPACES];
static int here;                                // какой стол на экране
static int taskbar_x, task_w = TASK_W;
static int dragging = -1;                       // окно, в котором зажата кнопка мыши

static space_t *current(void) { return &spaces[here]; }

static int inside(int px, int py, rect_t r) {
    return px >= r.x && px < r.x + r.w && py >= r.y && py < r.y + r.h;
}

static int focused(void) {                      // выбранное окно или -1
    return current()->count ? (int)current()->ids[current()->focus] : -1;
}

// где на экране стоит плитка номер i
static rect_t tile(const space_t *s, int i) {
    int width = gfx_width(), height = gfx_height() - WM_PANEL;
    rect_t r = {GAP, GAP, width - 2 * GAP, height - 2 * GAP};
    if (s->full || s->count == 1) return r;
    int half = (width - 3 * GAP) / 2;
    r.w = half;
    if (i == 0) return r;
    r.x = GAP * 2 + half;
    if (s->count == 3) {
        r.h = (height - 3 * GAP) / 2;
        if (i == 2) r.y += r.h + GAP;
    }
    return r;
}

static rect_t content(rect_t r) {
    return (rect_t){r.x + BORDER, r.y + BORDER + TITLE_H,
                    r.w - 2 * BORDER, r.h - TITLE_H - 2 * BORDER};
}

// сообщить программам стола, какого размера теперь их окна
static void arrange(const space_t *s) {
    for (int i = 0; i < s->count; i++) {
        rect_t r = content(tile(s, i));
        proc_send(s->ids[i], (app_event_t){.type = APP_RESIZE,
                  .x = r.w < WINDOW_MAX_W ? r.w : WINDOW_MAX_W,
                  .y = r.h < WINDOW_MAX_H ? r.h : WINDOW_MAX_H});
    }
    proc_changed();
}

// стол, на котором стоит окно; в index - номер плитки
static space_t *find(app_id id, int *index) {
    for (int n = 0; n < WM_WORKSPACES; n++)
        for (int i = 0; i < spaces[n].count; i++)
            if (spaces[n].ids[i] == id) {
                if (index) *index = i;
                return &spaces[n];
            }
    return NULL;
}

static void take(space_t *s, int index) {
    for (int i = index; i + 1 < s->count; i++) s->ids[i] = s->ids[i + 1];
    s->count--;
    if (s->focus > index || s->focus == s->count) s->focus--;
    if (s->focus < 0) s->focus = 0;
    s->full = 0;
    arrange(s);
}

static void put(space_t *s, app_id id) {
    s->ids[s->count] = id;
    s->focus = s->count++;
    s->full = 0;
    arrange(s);
}

void wm_add(app_id id) {
    for (int n = 0; n < WM_WORKSPACES; n++) {   // текущий, а если полон - следующий
        int space = (here + n) % WM_WORKSPACES;
        if (spaces[space].count < TILES) {
            here = space;
            put(&spaces[space], id);
            return;
        }
    }
}

void wm_remove(app_id id) {
    int i;
    space_t *s = find(id, &i);
    if (s) take(s, i);
    if (dragging == (int)id) dragging = -1;
}

void wm_raise(app_id id) {
    int i;
    space_t *s = find(id, &i);
    if (!s) return;
    here = (int)(s - spaces);
    if (s->full && s->focus != i) s->full = 0, arrange(s);
    s->focus = i;
    proc_changed();
}

void wm_reset(void) {
    for (int n = 0; n < WM_WORKSPACES; n++) spaces[n] = (space_t){0};
    here = 0;
    dragging = -1;
}

void wm_open(app_id id) {
    proc_start(id);
    wm_raise(id);
}

void wm_close(void) {
    if (focused() >= 0) proc_kill((app_id)focused());
}

void wm_focus(wm_side side) {
    space_t *s = current();
    if (s->count < 2) return;
    int i = s->focus;
    if (side == WM_LEFT) i = 0;
    else if (side == WM_RIGHT) i = i ? i : 1;
    else i = (i + (side == WM_DOWN ? 1 : s->count - 1)) % s->count;
    wm_raise(s->ids[i]);
}

void wm_promote(void) {
    space_t *s = current();
    if (s->count < 2) return;
    int i = s->focus ? s->focus : 1;            // с главного - поменяться с соседним
    app_id main = s->ids[0];
    s->ids[0] = s->ids[i];
    s->ids[i] = main;
    s->focus = s->focus ? 0 : i;
    arrange(s);
}

void wm_fullscreen(void) {
    space_t *s = current();
    if (!s->count) return;
    s->full = !s->full;
    arrange(s);
}

void wm_workspace(int number) {
    if (number < 0 || number >= WM_WORKSPACES) return;
    here = number;
    dragging = -1;
    proc_changed();
}

void wm_move(int number) {
    if (number < 0 || number >= WM_WORKSPACES || number == here) return;
    int id = focused();
    if (id < 0 || spaces[number].count == TILES) return;
    take(current(), current()->focus);
    put(&spaces[number], (app_id)id);
}

int wm_empty(void) { return !current()->count; }

icon_id wm_icon(app_id id) {
    static const icon_id ICON[APP_COUNT] = {ICON_MINES, ICON_PAINT, ICON_NOTES, ICON_ABOUT, ICON_FOLDER,
                                            ICON_SETTINGS, ICON_TERMINAL};
    return ICON[id];
}

// кнопка закрытия в правом углу заголовка
static rect_t close_button(rect_t r) { return (rect_t){r.x + r.w - 24, r.y + 3, 20, 20}; }

static void draw_window(app_id id, rect_t r, int active) {
    const proc_t *p = proc_get(id);
    gfx_fill(r.x, r.y, r.w, r.h, active ? theme->accent2 : THEME_SHADOW);   // рамка
    gfx_gradient(r.x + BORDER, r.y + BORDER, r.w - 2 * BORDER, TITLE_H,
                 active ? theme->accent : THEME_SHADOW, active ? theme->accent2 : THEME_FACE);
    gfx_icon(r.x + 8, r.y + 6, wm_icon(id), 16);
    gfx_text(r.x + 30, r.y, p->title, THEME_LIGHT, FONT_BOLD);

    rect_t b = close_button(r);
    gfx_bevel(b.x, b.y, b.w, 18, 0);
    for (int i = 0; i < 8; i++) {                   // крестик
        gfx_fill(b.x + 6 + i, b.y + 5 + i, 2, 1, THEME_BLACK);
        gfx_fill(b.x + 13 - i, b.y + 5 + i, 2, 1, THEME_BLACK);
    }

    rect_t c = content(r);
    gfx_fill(c.x, c.y, c.w, c.h, THEME_FACE);
    // пока программа не перерисовалась, картинка может быть старого размера
    if (p->shown_w <= c.w && p->shown_h <= c.h)
        gfx_blit(c.x, c.y, p->shown_w, p->shown_h, p->surface);
}

void wm_draw_windows(void) {
    const space_t *s = current();
    if (s->full && s->count) {
        draw_window(s->ids[s->focus], tile(s, s->focus), 1);
        return;
    }
    for (int i = 0; i < s->count; i++) draw_window(s->ids[i], tile(s, i), i == s->focus);
}

static rect_t space_button(int n) {
    return (rect_t){taskbar_x + n * (SPACE_W + 2), gfx_height() - 35, SPACE_W, 31};
}

static rect_t task_button(int i) {
    int x = taskbar_x + WM_WORKSPACES * (SPACE_W + 2) + 8;
    return (rect_t){x + i * (task_w + 4), gfx_height() - 35, task_w, 31};
}

void wm_draw_taskbar(int x, int room) {
    const space_t *s = current();
    taskbar_x = x;
    room -= WM_WORKSPACES * (SPACE_W + 2) + 8;
    task_w = s->count && room / s->count - 4 < TASK_W ? room / s->count - 4 : TASK_W;

    for (int n = 0; n < WM_WORKSPACES; n++) {
        rect_t b = space_button(n);
        char label[] = {(char)('1' + n), 0};
        gfx_bevel(b.x, b.y, b.w, b.h, n == here);
        gfx_text_center(b.x, b.y + 8, b.w, label,
                        n == here || spaces[n].count ? THEME_TEXT : THEME_SHADOW, FONT_SMALL);
    }
    for (int i = 0; i < s->count; i++) {
        rect_t b = task_button(i);
        gfx_bevel(b.x, b.y, b.w, b.h, i == s->focus);
        gfx_icon(b.x + 6, b.y + 8, wm_icon(s->ids[i]), 16);
        gfx_text(b.x + 26, b.y + 8, proc_get(s->ids[i])->title, THEME_TEXT, FONT_SMALL);
    }
}

static void send_mouse(app_id id, int type, int px, int py, int button) {
    int i;
    space_t *s = find(id, &i);
    if (!s) return;
    rect_t c = content(tile(s, i));
    proc_send(id, (app_event_t){.type = type, .button = button, .x = px - c.x, .y = py - c.y});
}

int wm_mouse_down(int px, int py, int button) {
    space_t *s = current();
    for (int n = 0; n < WM_WORKSPACES; n++)
        if (inside(px, py, space_button(n))) {
            if (button == 1) wm_workspace(n);
            return 1;
        }
    for (int i = 0; i < s->count; i++)
        if (inside(px, py, task_button(i))) {
            if (button == 1) wm_raise(s->ids[i]);
            return 1;
        }
    for (int i = 0; i < s->count; i++) {
        rect_t r = tile(s, i);
        if ((s->full && i != s->focus) || !inside(px, py, r)) continue;
        app_id id = s->ids[i];
        if (button == 1 && inside(px, py, close_button(r))) { proc_kill(id); return 1; }
        wm_raise(id);
        if (inside(px, py, content(r))) {
            if (button == 1) dragging = (int)id;
            send_mouse(id, APP_CLICK, px, py, button);
        }
        return 1;
    }
    return 0;
}

void wm_mouse_drag(int px, int py) {
    if (dragging >= 0) send_mouse((app_id)dragging, APP_DRAG, px, py, 1);
}

void wm_mouse_up(void) { dragging = -1; }

void wm_key(int key) {
    if (focused() >= 0) proc_send((app_id)focused(), (app_event_t){.type = APP_KEY, .key = key});
}
