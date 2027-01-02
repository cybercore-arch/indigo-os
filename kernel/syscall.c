#include <stddef.h>
#include "fs.h"
#include "panic.h"
#include "pmm.h"
#include "proc.h"
#include "syscall.h"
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

static int copy_entries(uint64_t address, uint64_t max, int count) {
    fs_entry_t *out = user(address, max * sizeof(fs_entry_t));
    if (!out) return 0;
    for (int i = 0; i < count; i++) out[i] = *found[i];
    return count;
}

static int clamp(uint64_t max) { return max < FS_MAX_RECORDS ? (int)max : FS_MAX_RECORDS; }

static int make_window(uint64_t title, uint64_t w, uint64_t h, int x, int y) {
    proc_t *p = proc_current();
    char name[TITLE_BYTES];
    if (p->surface || !w || !h || w > WINDOW_MAX_W || h > WINDOW_MAX_H) return 0;
    if (!user_string(title, name, TITLE_BYTES)) return 0;
    p->surface = pmm_alloc((w * h * 4 + PAGE - 1) / PAGE);
    if (!p->surface) return 0;
    p->width = (int)w;
    p->height = (int)h;
    for (int i = 0; i < TITLE_BYTES; i++) p->title[i] = name[i];
    wm_add(proc_current_id(), x, y);
    proc_changed();
    return 1;
}

static int present(uint64_t pixels) {
    proc_t *p = proc_current();
    const uint32_t *src = user(pixels, (uint64_t)p->width * p->height * 4);
    if (!p->surface || !src) return 0;
    for (int i = 0; i < p->width * p->height; i++) p->surface[i] = src[i];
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
        const fs_entry_t *e = fs_get((uint32_t)a);
        if (!out || !e) return 0;
        *out = *e;
        return 1;
    }
    case SYS_FS_LIST: return copy_entries(b, clamp(c), fs_list((uint32_t)a, found, clamp(c)));
    case SYS_FS_TRASH: return copy_entries(a, clamp(b), fs_trash(found, clamp(b)));
    case SYS_FS_VERSIONS: return copy_entries(b, clamp(c), fs_versions((uint32_t)a, found, clamp(c)));
    case SYS_FS_CREATE:
        return user_string(b, name, FS_NAME) ? fs_create((uint32_t)a, name, (fs_type)(c == FS_DIR ? FS_DIR : FS_FILE)) : 0;
    case SYS_FS_RENAME: return user_string(b, name, FS_NAME) && fs_rename((uint32_t)a, name);
    case SYS_FS_DELETE: return fs_delete((uint32_t)a);
    case SYS_FS_WRITE: {
        const void *data = user(b, c);
        return data && c < 0x1000000 && fs_write((uint32_t)a, data, (uint32_t)c);
    }
    case SYS_FS_READ: {
        void *data = user(b, c);
        return data && c < 0x1000000 ? fs_read((uint32_t)a, data, (uint32_t)c) : -1;
    }
    case SYS_FS_FREE_NAME: {
        char *out = user(d, FS_NAME);
        if (!out || !user_string(b, name, FS_NAME) || !user_string(c, ext, FS_NAME)) return 0;
        fs_free_name((uint32_t)a, name, ext, out);
        return 1;
    }
    case SYS_FS_RESTORE: return fs_restore((uint32_t)a);
    case SYS_FS_EMPTY_TRASH: return fs_empty_trash();
    case SYS_FS_REVERT: return fs_revert((uint32_t)a);
    default: return -1;
    }
}

void syscall(frame_t *f) {
    uint64_t number = f->rax, a = f->rdi, b = f->rsi, c = f->rdx, d = f->rcx, e = f->r8;
    int64_t result = 0;
    switch (number) {
    case SYS_EXIT: proc_kill(proc_current_id()); return;
    case SYS_WINDOW: result = make_window(a, b, c, (int)d, (int)e); break;
    case SYS_PRESENT: result = present(a); break;
    case SYS_EVENT: result = next_event(f, a, b != 0); break;
    case SYS_LAUNCH:
        if (a < APP_COUNT && proc_start((app_id)a)) {
            if (b) proc_send((app_id)a, (app_event_t){.type = APP_OPEN, .file = (uint32_t)b});
            wm_raise((app_id)a);
            result = 1;
        }
        break;
    case SYS_GET_DIR:
        if (current_dir && !fs_get(current_dir)) current_dir = FS_ROOT;
        result = current_dir;
        break;
    case SYS_SET_DIR: current_dir = (uint32_t)a; break;
    case SYS_PANIC: panic_test(); break;
    default: result = file_call(number, a, b, c, d);
    }
    f->rax = (uint64_t)result;
}
