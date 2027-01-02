// IndigoFS: файлы и папки
#include <stddef.h>
#include "clock.h"
#include "fs_internal.h"

static int compare(const char *a, const char *b) {
    while (*a && *a == *b) a++, b++;
    return (uint8_t)*a - (uint8_t)*b;
}

int fs_slot(uint32_t uid) {
    if (uid == FS_ROOT) return -1;
    for (int i = 0; i < FS_MAX_RECORDS; i++)
        if (fs_entries[i].type && fs_entries[i].uid == uid) return i;
    return -1;
}

int fs_alive(const fs_entry_t *e) {
    for (int depth = 0; depth < FS_MAX_RECORDS; depth++) {     // защита от петли на диске
        if (e->deleted) return 0;
        if (e->parent == FS_ROOT) return 1;
        int up = fs_slot(e->parent);
        if (up < 0) return 0;
        e = &fs_entries[up];
    }
    return 0;
}

int fs_within(uint32_t uid, uint32_t dir) {
    int slot = fs_state() == FS_OK ? fs_slot(uid) : -1;
    for (int depth = 0; slot >= 0 && depth < FS_MAX_RECORDS; depth++) {
        uint32_t parent = fs_entries[slot].parent;
        if (parent == dir) return 1;
        slot = fs_slot(parent);
    }
    return 0;
}

static int live_slot(uint32_t uid) {
    int slot = fs_state() == FS_OK ? fs_slot(uid) : -1;
    if (slot < 0 || fs_entries[slot].type == FS_VERSION || !fs_alive(&fs_entries[slot])) return -1;
    return slot;
}

const fs_entry_t *fs_get(uint32_t uid) {
    int slot = live_slot(uid);
    return slot < 0 ? NULL : &fs_entries[slot];
}

static int before(const fs_entry_t *a, const fs_entry_t *b) {
    if (a->type != b->type) return a->type == FS_DIR;
    return compare(a->name, b->name) < 0;
}

int fs_list(uint32_t dir, const fs_entry_t **out, int max) {
    int n = 0;
    if (fs_state() != FS_OK || (dir != FS_ROOT && !fs_get(dir))) return 0;
    for (int i = 0; i < FS_MAX_RECORDS && n < max; i++) {
        const fs_entry_t *e = &fs_entries[i];
        if (!e->type || e->type == FS_VERSION || e->deleted || e->parent != dir) continue;
        int at = n++;
        for (; at > 0 && before(e, out[at - 1]); at--) out[at] = out[at - 1];
        out[at] = e;
    }
    return n;
}

int fs_name_taken(uint32_t dir, const char *name) {
    for (int i = 0; i < FS_MAX_RECORDS; i++) {
        const fs_entry_t *e = &fs_entries[i];
        if (e->type && e->type != FS_VERSION && !e->deleted && e->parent == dir && !compare(e->name, name))
            return 1;
    }
    return 0;
}

static int good_name(const char *name) {
    int n = 0;
    for (; name[n]; n++)
        if (name[n] == '/') return 0;
    return n > 0 && n < FS_NAME;
}

static void set_name(fs_entry_t *e, const char *name) {
    int i = 0;
    for (; name[i] && i < FS_NAME - 1; i++) e->name[i] = name[i];
    for (; i < FS_NAME; i++) e->name[i] = 0;
}

uint32_t fs_create(uint32_t dir, const char *name, fs_type type) {
    if (fs_state() != FS_OK || !good_name(name) || fs_name_taken(dir, name)) return 0;
    if (dir != FS_ROOT && (!fs_get(dir) || fs_get(dir)->type != FS_DIR)) return 0;
    int slot = fs_new_slot(0);
    if (slot < 0) return 0;
    uint32_t number = fs_next_number();
    fs_entries[slot] = (fs_entry_t){.uid = number, .parent = dir, .type = (uint8_t)type,
                                    .order = number, .time = clock_now()};
    set_name(&fs_entries[slot], name);
    if (fs_save_entry(slot)) return number;
    fs_entries[slot].type = 0;
    return 0;
}

int fs_rename(uint32_t uid, const char *name) {
    int slot = live_slot(uid);
    if (slot < 0 || !good_name(name)) return 0;
    if (!compare(fs_entries[slot].name, name)) return 1;
    if (fs_name_taken(fs_entries[slot].parent, name)) return 0;
    set_name(&fs_entries[slot], name);
    return fs_save_entry(slot);
}

int fs_move(uint32_t uid, uint32_t dir) {
    int slot = live_slot(uid);
    if (slot < 0 || uid == dir || fs_within(dir, uid) || fs_name_taken(dir, fs_entries[slot].name)) return 0;
    fs_entries[slot].parent = dir;
    return fs_save_entry(slot);
}

int fs_delete(uint32_t uid) {
    int slot = live_slot(uid);
    if (slot < 0) return 0;
    fs_entries[slot].deleted = 1;
    fs_entries[slot].order = fs_next_number();
    fs_entries[slot].time = clock_now();
    return fs_save_entry(slot);
}

static int same_content(const fs_entry_t *e, const uint8_t *data, uint32_t size) {
    static uint8_t buf[SECTOR];
    if (e->size != size) return 0;
    uint32_t block = e->first;
    for (uint32_t done = 0; done < size; block = fs_table[block]) {
        if (!fs_data_read(block, buf)) return 0;
        for (int j = 0; j < SECTOR && done < size; j++, done++)
            if (buf[j] != data[done]) return 0;
    }
    return 1;
}

static int write_chain(const uint8_t *data, uint32_t size, uint32_t *first) {
    static uint8_t buf[SECTOR];
    uint32_t last = 0, b = 1;                           // блок 0 не используем
    *first = 0;
    for (uint32_t done = 0; done < size; done += SECTOR) {
        while (fs_table[b]) b++;
        for (uint32_t j = 0; j < SECTOR; j++) buf[j] = done + j < size ? data[done + j] : 0;
        if (!fs_data_write(b, buf)) { fs_free_chain(*first); return 0; }
        fs_set_block(b, END);
        if (last) fs_set_block(last, b);
        else *first = b;
        last = b;
    }
    return 1;
}

// Новое пишем рядом со старым, а старое становится версией: ничего не пропадает
int fs_write(uint32_t uid, const void *data, uint32_t size) {
    int slot = live_slot(uid);
    if (slot < 0 || fs_entries[slot].type != FS_FILE) return 0;
    if (same_content(&fs_entries[slot], data, size)) return 1;

    int keep_old = fs_entries[slot].size > 0;
    int copy = keep_old ? fs_new_slot(0) : -1;
    if (keep_old && copy < 0) return 0;
    if (!fs_make_space(size / SECTOR + (size % SECTOR != 0), 0)) return 0;
    if (keep_old && fs_entries[copy].type) return 0;

    uint32_t first;
    if (!write_chain(data, size, &first) || !fs_save_table()) return 0;
    fs_entry_t *e = &fs_entries[slot];
    if (keep_old) {
        uint32_t number = fs_next_number();
        fs_entries[copy] = (fs_entry_t){.uid = number, .parent = uid, .type = FS_VERSION,
                                        .first = e->first, .size = e->size,
                                        .order = number, .time = e->time};
        if (!fs_save_entry(copy)) return 0;
    }
    e->first = first;
    e->size = size;
    e->time = clock_now();
    return fs_save_entry(slot);
}

int fs_read(uint32_t uid, void *out, uint32_t max) {
    static uint8_t buf[SECTOR];
    int slot = live_slot(uid);
    if (slot < 0 || fs_entries[slot].type != FS_FILE) return -1;
    uint32_t size = fs_entries[slot].size < max ? fs_entries[slot].size : max;
    uint32_t block = fs_entries[slot].first, done = 0;
    uint8_t *dst = out;
    for (; done < size; block = fs_table[block]) {
        if (!fs_data_read(block, buf)) return -1;
        for (int j = 0; j < SECTOR && done < size; j++) dst[done++] = buf[j];
    }
    return (int)done;
}

void fs_free_name(uint32_t dir, const char *stem, const char *ext, char out[FS_NAME]) {
    for (int number = 1; number <= FS_MAX_RECORDS + 1; number++) {
        char digits[8];
        int n = 0, d = 0, tail = 0;
        while (ext[tail]) tail++;
        if (number > 1)
            for (int v = number; v; v /= 10) digits[d++] = (char)('0' + v % 10);
        int room = FS_NAME - 1 - tail - (d ? d + 1 : 0);
        while (stem[n] && n < room) out[n] = stem[n], n++;
        while (n && stem[n] && ((uint8_t)stem[n] & 0xC0) == 0x80) n--;   // букву не режем
        if (d) out[n++] = ' ';
        while (d) out[n++] = digits[--d];
        for (int i = 0; i < tail && n < FS_NAME - 1; i++) out[n++] = ext[i];
        out[n] = 0;
        if (!fs_name_taken(dir, out)) return;
    }
}
