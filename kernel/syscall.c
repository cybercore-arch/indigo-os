#include <stddef.h>
#include "clock.h"
#include "fs.h"
#include "panic.h"
#include "pmm.h"
#include "proc.h"
#include "syscall.h"
#include "session.h"
#include "users.h"
#include "vmm.h"
#include "wm.h"

static uint32_t current_dir;          // папка, открытая в Проводнике
static const fs_entry_t *found[FS_MAX_RECORDS];

// указателям программы не верим: вдруг она подсунет адрес ядра
static void *user(uint64_t address, uint64_t size) {
    return vmm_user_ok(proc_current()->space, address, size) ? (void *)address : NULL;
}

static int user_string(uint64_t address, char *out, int size) {
    for (int i = 0; i < size; i++) {
        const char *c = user(address + i, 1);
        if (!c) return 0;
        if (!(out[i] = *c)) return 1;
    }
    return 0;                                          // слишком длинная
}

// для программы её личная папка - это корень диска
static uint32_t real_dir(uint64_t dir) { return dir ? (uint32_t)dir : users_home(); }
static int own(uint64_t uid) { return fs_within((uint32_t)uid, users_home()); }
static int own_dir(uint64_t dir) { return !dir || own(dir); }

static void hide_home(fs_entry_t *e) {
    if (e->parent == users_home()) e->parent = FS_ROOT;
}

static int copy_entries(uint64_t address, uint64_t max, int count) {
    fs_entry_t *out = user(address, max * sizeof(fs_entry_t));
    if (!out) return 0;
    int n = 0;
    for (int i = 0; i < count && n < (int)max; i++) {
        if (!own(found[i]->uid)) continue;
        out[n] = *found[i];
        hide_home(&out[n++]);
    }
    return n;
}

static int clamp(uint64_t max) { return max < FS_MAX_RECORDS ? (int)max : FS_MAX_RECORDS; }

static int make_window(uint64_t title) {
    proc_t *p = proc_current();
    char name[TITLE_BYTES];
    if (p->surface) return 0;
    if (!user_string(title, name, TITLE_BYTES)) return 0;
    p->surface = pmm_alloc(SURFACE_PAGES);              // сразу под самое большое окно
    if (!p->surface) return 0;
    for (int i = 0; i < TITLE_BYTES; i++) p->title[i] = name[i];
    wm_add(proc_current_id());
    return 1;
}

static int present(uint64_t pixels, uint64_t w, uint64_t h) {
    proc_t *p = proc_current();
    if (!p->surface || w > WINDOW_MAX_W || h > WINDOW_MAX_H) return 0;
    const uint32_t *src = user(pixels, w * h * 4);
    if (!src) return 0;
    for (uint64_t i = 0; i < w * h; i++) p->surface[i] = src[i];
    p->shown_w = (int)w;
    p->shown_h = (int)h;
    proc_changed();
    return 1;
}

// 1 - событие записано; если ждать, а событий нет, вызов повторится после пробуждения
static int next_event(frame_t *f, uint64_t address, int wait) {
    proc_t *p = proc_current();
    app_event_t *out = user(address, sizeof(*out));
    if (!out) return 0;
    if (p->head != p->tail) {
        *out = p->queue[p->tail++ % QUEUE_SIZE];
        return 1;
    }
    if (wait) {
        p->blocked = 1;
        f->rip -= 2;                                   // снова выполнить int 0x80
        return SYS_EVENT;
    }
    return 0;
}

static int64_t file_call(uint64_t number, uint64_t a, uint64_t b, uint64_t c, uint64_t d) {
    char name[FS_NAME], ext[FS_NAME];
    switch (number) {
    case SYS_FS_STATE: return fs_state();
    case SYS_FS_GET: {
        fs_entry_t *out = user(b, sizeof(*out));
        const fs_entry_t *e = own(a) ? fs_get((uint32_t)a) : NULL;
        if (!out || !e) return 0;
        *out = *e;
        hide_home(out);
        return 1;
    }
    case SYS_FS_LIST:
        return own_dir(a) ? copy_entries(b, clamp(c), fs_list(real_dir(a), found, FS_MAX_RECORDS)) : 0;
    case SYS_FS_TRASH: return copy_entries(a, clamp(b), fs_trash(found, FS_MAX_RECORDS));
    case SYS_FS_VERSIONS:
        return own(a) ? copy_entries(b, clamp(c), fs_versions((uint32_t)a, found, FS_MAX_RECORDS)) : 0;
    case SYS_FS_CREATE:
        if (!own_dir(a) || !user_string(b, name, FS_NAME)) return 0;
        return fs_create(real_dir(a), name, c == FS_DIR ? FS_DIR : FS_FILE);
    case SYS_FS_RENAME: return own(a) && user_string(b, name, FS_NAME) && fs_rename((uint32_t)a, name);
    case SYS_FS_DELETE: return own(a) && fs_delete((uint32_t)a);
    case SYS_FS_WRITE: {
        const void *data = user(b, c);
        return own(a) && data && c < 0x1000000 && fs_write((uint32_t)a, data, (uint32_t)c);
    }
    case SYS_FS_READ: {
        void *data = user(b, c);
        return own(a) && data && c < 0x1000000 ? fs_read((uint32_t)a, data, (uint32_t)c) : -1;
    }
    case SYS_FS_FREE_NAME: {
        char *out = user(d, FS_NAME);
        if (!own_dir(a) || !out || !user_string(b, name, FS_NAME) || !user_string(c, ext, FS_NAME)) return 0;
        fs_free_name(real_dir(a), name, ext, out);
        return 1;
    }
    case SYS_FS_RESTORE: return own(a) && fs_restore_to((uint32_t)a, users_home());
    case SYS_FS_EMPTY_TRASH: return fs_empty_trash_in(users_home());
    case SYS_FS_REVERT: return own(a) && fs_revert((uint32_t)a);
    default: return -1;
    }
}

static int account_call(uint64_t number, uint64_t a, uint64_t b) {
    char first[FIELD_SIZE], second[FIELD_SIZE];
    if (!user_string(a, first, FIELD_SIZE) || !user_string(b, second, FIELD_SIZE)) return 0;
    if (number == SYS_ADD_USER) return users_add(first, second) >= 0;
    return users_set_password(first, second);
}

void syscall_reset(void) { current_dir = FS_ROOT; }

void syscall(frame_t *f) {
    uint64_t number = f->rax, a = f->rdi, b = f->rsi, c = f->rdx, d = f->rcx;
    int64_t result = 0;
    switch (number) {
    case SYS_EXIT: proc_kill(proc_current_id()); return;
    case SYS_WINDOW: result = make_window(a); break;
    case SYS_PRESENT: result = present(a, b, c); break;
    case SYS_EVENT: result = next_event(f, a, b != 0); break;
    case SYS_LAUNCH:
        if (a < APP_COUNT && proc_start((app_id)a)) {
            if (b) proc_send((app_id)a, (app_event_t){.type = APP_OPEN, .file = (uint32_t)b});
            wm_raise((app_id)a);
            result = 1;
        }
        break;
    case SYS_GET_DIR:
        if (current_dir && (!own(current_dir) || !fs_get(current_dir))) current_dir = FS_ROOT;
        result = current_dir;
        break;
    case SYS_SET_DIR: current_dir = (uint32_t)a; break;
    case SYS_PANIC: panic_test(); break;
    case SYS_SETTINGS: {
        settings_t *out = user(a, sizeof(*out));
        if (out) *out = session_settings();
        break;
    }
    case SYS_SET_SETTINGS: {
        const settings_t *in = user(a, sizeof(*in));
        if (in) session_set(*in);
        break;
    }
    case SYS_USER_NAME: {
        char *out = user(a, FIELD_SIZE);
        const char *name = users_current() < 0 ? "" : users_name(users_current());
        for (int i = 0; out && i < FIELD_SIZE; i++)
            if (!(out[i] = name[i])) break;
        break;
    }
    case SYS_TIME: result = clock_now(); break;
    case SYS_ADD_USER:
    case SYS_SET_PASSWORD: result = account_call(number, a, b); break;
    default: result = file_call(number, a, b, c, d);
    }
    f->rax = (uint64_t)result;
}
