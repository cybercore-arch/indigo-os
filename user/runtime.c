// Начало каждой программы: окно и цикл событий
#include <stddef.h>
#include "app.h"
#include "gfx.h"
#include "sys.h"
#include "theme.h"

static uint32_t pixels[WINDOW_MAX_W * WINDOW_MAX_H];

static void draw(void) {
    gfx_fill(0, 0, app.width, app.height, THEME_FACE);
    app.draw(0, 0);
    sys_call(SYS_PRESENT, (uint64_t)pixels, 0, 0, 0, 0);
}

static void handle(const app_event_t *e) {
    if (e->type == APP_SETTINGS_CHANGED) settings_apply(sys_settings());
    if (e->type == APP_CLICK && app.click) app.click(e->x, e->y, e->button);
    if (e->type == APP_DRAG && app.drag) app.drag(e->x, e->y);
    if (e->type == APP_KEY && app.key) app.key(e->key);
    if (e->type == APP_OPEN && app.open_file) app.open_file(e->file);
}

static int next(app_event_t *e, int wait) {
    return (int)sys_call(SYS_EVENT, (uint64_t)e, wait, 0, 0, 0);
}

__attribute__((section(".text.start"))) void _start(void) {
    gfx_target(pixels, app.width, app.height);
    if (sys_call(SYS_WINDOW, (uint64_t)app.title, app.width, app.height, app.start_x, app.start_y)) {
        settings_apply(sys_settings());
        if (app.open) app.open();
        draw();
        app_event_t e;
        for (;;) {
            if (!next(&e, 1)) continue;
            do handle(&e); while (next(&e, 0));      // сначала все события, потом один кадр
            draw();
        }
    }
    sys_call(SYS_EXIT, 0, 0, 0, 0, 0);
    for (;;) {}
}
