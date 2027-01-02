#include "proc.h"
#include "session.h"
#include "syscall.h"
#include "users.h"
#include "wm.h"

static settings_t settings;

static void apply(void) {
    settings_apply(settings);
    for (int id = 0; id < APP_COUNT; id++)
        proc_send(id, (app_event_t){.type = APP_SETTINGS_CHANGED});
    proc_changed();
}

void session_start(void) {
    settings = users_settings();
    apply();
}

void session_end(void) {
    for (int id = 0; id < APP_COUNT; id++) proc_kill(id);
    wm_reset();
    syscall_reset();
    users_logout();
    settings = (settings_t){0};
    apply();
}

settings_t session_settings(void) { return settings; }

void session_set(settings_t s) {
    if (s.theme >= THEME_COUNT || s.wallpaper >= WALLPAPER_COUNT || s.font >= FONT_SET_COUNT) return;
    settings = s;
    users_set_settings(s);
    apply();
}
