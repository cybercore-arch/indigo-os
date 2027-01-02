// Переходники к системным вызовам: для программ они выглядят как обычные функции
#include <stddef.h>
#include "fs.h"
#include "sys.h"

#define CALL(n, a, b, c, d) sys_call(n, (uint64_t)(a), (uint64_t)(b), (uint64_t)(c), (uint64_t)(d), 0)

uint64_t sys_call(uint64_t number, uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e) {
    register uint64_t r8 __asm__("r8") = e;
    __asm__ volatile("int $0x80"
                     : "+a"(number)
                     : "D"(a), "S"(b), "d"(c), "c"(d), "r"(r8)
                     : "memory");
    return number;
}

void sys_launch(app_id id, uint32_t file) { CALL(SYS_LAUNCH, id, file, 0, 0); }
uint32_t sys_current_dir(void) { return (uint32_t)CALL(SYS_GET_DIR, 0, 0, 0, 0); }
void sys_set_dir(uint32_t dir) { CALL(SYS_SET_DIR, dir, 0, 0, 0); }
void sys_panic_test(void) { CALL(SYS_PANIC, 0, 0, 0, 0); }

settings_t sys_settings(void) {
    settings_t s = {0};
    CALL(SYS_SETTINGS, &s, 0, 0, 0);
    return s;
}
void sys_set_settings(settings_t s) { CALL(SYS_SET_SETTINGS, &s, 0, 0, 0); }
int sys_add_user(const char *name, const char *password) {
    return (int)CALL(SYS_ADD_USER, name, password, 0, 0);
}
int sys_set_password(const char *old, const char *new) {
    return (int)CALL(SYS_SET_PASSWORD, old, new, 0, 0);
}

void sys_user_name(char name[32]) {
    name[0] = 0;
    CALL(SYS_USER_NAME, name, 0, 0, 0);
}
uint32_t sys_time(void) { return (uint32_t)CALL(SYS_TIME, 0, 0, 0, 0); }
void sys_exit(void) { CALL(SYS_EXIT, 0, 0, 0, 0); }

static fs_entry_t copies[FS_MAX_RECORDS];       // сюда ядро кладёт списки

fs_status fs_state(void) { return (fs_status)CALL(SYS_FS_STATE, 0, 0, 0, 0); }

// несколько копий по кругу: можно держать сразу несколько результатов
const fs_entry_t *fs_get(uint32_t uid) {
    static fs_entry_t slots[16];
    static int next;
    fs_entry_t *e = &slots[next];
    if (!CALL(SYS_FS_GET, uid, e, 0, 0)) return NULL;
    next = (next + 1) % 16;
    return e;
}

static int pointers(const fs_entry_t **out, int n) {
    for (int i = 0; i < n; i++) out[i] = &copies[i];
    return n;
}

int fs_list(uint32_t dir, const fs_entry_t **out, int max) {
    return pointers(out, (int)CALL(SYS_FS_LIST, dir, copies, max, 0));
}
int fs_trash(const fs_entry_t **out, int max) {
    return pointers(out, (int)CALL(SYS_FS_TRASH, copies, max, 0, 0));
}
int fs_versions(uint32_t file, const fs_entry_t **out, int max) {
    return pointers(out, (int)CALL(SYS_FS_VERSIONS, file, copies, max, 0));
}
uint32_t fs_create(uint32_t dir, const char *name, fs_type type) {
    return (uint32_t)CALL(SYS_FS_CREATE, dir, name, type, 0);
}
int fs_rename(uint32_t uid, const char *name) { return (int)CALL(SYS_FS_RENAME, uid, name, 0, 0); }
int fs_delete(uint32_t uid) { return (int)CALL(SYS_FS_DELETE, uid, 0, 0, 0); }
int fs_write(uint32_t uid, const void *data, uint32_t size) {
    return (int)CALL(SYS_FS_WRITE, uid, data, size, 0);
}
int fs_read(uint32_t uid, void *buf, uint32_t max) { return (int)CALL(SYS_FS_READ, uid, buf, max, 0); }
void fs_free_name(uint32_t dir, const char *stem, const char *ext, char out[FS_NAME]) {
    out[0] = 0;
    CALL(SYS_FS_FREE_NAME, dir, stem, ext, out);
}
int fs_restore(uint32_t uid) { return (int)CALL(SYS_FS_RESTORE, uid, 0, 0, 0); }
int fs_empty_trash(void) { return (int)CALL(SYS_FS_EMPTY_TRASH, 0, 0, 0, 0); }
int fs_revert(uint32_t version) { return (int)CALL(SYS_FS_REVERT, version, 0, 0, 0); }
