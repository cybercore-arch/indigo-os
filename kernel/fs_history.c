// IndigoFS, машина времени: корзина, версии и освобождение самого старого
#include <stddef.h>
#include "clock.h"
#include "fs_internal.h"

static uint32_t blocks_of(uint32_t size) { return size / SECTOR + (size % SECTOR != 0); }

// можно ли стереть запись насовсем, если понадобится место
static int is_old(const fs_entry_t *e) {
    return e->type && (e->type == FS_VERSION || e->deleted);
}

// стирает запись вместе с тем, что внутри неё, и с её версиями
static int purge(int slot) {
    uint32_t uid = fs_entries[slot].uid, first = fs_entries[slot].first;
    fs_entries[slot] = (fs_entry_t){0};
    if (!fs_save_entry(slot)) return 0;
    fs_free_chain(first);
    for (int i = 0; i < FS_MAX_RECORDS; i++)
        if (fs_entries[i].type && fs_entries[i].parent == uid && !purge(i)) return 0;
    return fs_save_table();
}

static int purge_oldest(uint32_t keep) {
    int oldest = -1;
    for (int i = 0; i < FS_MAX_RECORDS; i++) {
        const fs_entry_t *e = &fs_entries[i];
        if (!is_old(e) || e->uid == keep) continue;
        if (oldest < 0 || e->order < fs_entries[oldest].order) oldest = i;
    }
    return oldest >= 0 && purge(oldest);
}

int fs_new_slot(uint32_t keep) {
    do {
        for (int i = 0; i < FS_MAX_RECORDS; i++)
            if (!fs_entries[i].type) return i;
    } while (purge_oldest(keep));
    return -1;
}

static uint32_t free_blocks(void) {
    uint32_t n = 0;
    for (uint32_t b = 1; b < fs_blocks; b++) n += !fs_table[b];
    return n;
}

int fs_make_space(uint32_t need, uint32_t keep) {
    uint32_t free = free_blocks(), old = 0;
    if (free >= need) return 1;
    for (int i = 0; i < FS_MAX_RECORDS; i++) {
        const fs_entry_t *e = &fs_entries[i];
        if (e->type && e->uid != keep && (e->type == FS_VERSION || !fs_alive(e)))
            old += blocks_of(e->size);
    }
    if (free + old < need) return 0;          // всё равно не влезет: историю не трогаем
    while (free_blocks() < need)
        if (!purge_oldest(keep)) return 0;
    return 1;
}

// собирает записи от новых к старым
static int collect(const fs_entry_t **out, int max, int (*want)(const fs_entry_t *, uint32_t),
                   uint32_t arg) {
    int n = 0;
    if (fs_state() != FS_OK) return 0;
    for (int i = 0; i < FS_MAX_RECORDS && n < max; i++) {
        const fs_entry_t *e = &fs_entries[i];
        if (!e->type || !want(e, arg)) continue;
        int at = n++;
        for (; at > 0 && e->order > out[at - 1]->order; at--) out[at] = out[at - 1];
        out[at] = e;
    }
    return n;
}

static int in_trash(const fs_entry_t *e, uint32_t unused) {
    (void)unused;
    return e->type != FS_VERSION && e->deleted;
}

static int version_of(const fs_entry_t *e, uint32_t file) {
    return e->type == FS_VERSION && e->parent == file;
}

int fs_trash(const fs_entry_t **out, int max) { return collect(out, max, in_trash, 0); }

int fs_versions(uint32_t file, const fs_entry_t **out, int max) {
    return fs_get(file) ? collect(out, max, version_of, file) : 0;
}

// если папки уже нет, возвращаем в корень; если имя занято - даём похожее
int fs_restore(uint32_t uid) { return fs_restore_to(uid, FS_ROOT); }

int fs_restore_to(uint32_t uid, uint32_t fallback) {
    int slot = fs_state() == FS_OK ? fs_slot(uid) : -1;
    if (slot < 0 || !in_trash(&fs_entries[slot], 0)) return 0;
    fs_entry_t *e = &fs_entries[slot];
    if (e->parent != FS_ROOT && !fs_get(e->parent)) e->parent = fallback;
    if (fs_name_taken(e->parent, e->name)) {
        char stem[FS_NAME], ext[FS_NAME] = "", name[FS_NAME];
        int dot = -1, n = 0;
        for (; e->name[n]; n++)
            if (e->name[n] == '.' && e->type == FS_FILE) dot = n;
        if (dot < 0) dot = n;
        for (int i = 0; i < dot; i++) stem[i] = e->name[i];
        stem[dot] = 0;
        for (int i = dot; i <= n; i++) ext[i - dot] = e->name[i];
        fs_free_name(e->parent, stem, ext, name);
        for (int i = 0; i < FS_NAME; i++) e->name[i] = name[i];
    }
    e->deleted = 0;
    return fs_save_entry(slot);
}

int fs_empty_trash_in(uint32_t dir) {
    if (fs_state() != FS_OK) return 0;
    for (int i = 0; i < FS_MAX_RECORDS; i++)
        if (fs_entries[i].type && in_trash(&fs_entries[i], 0) && fs_within(fs_entries[i].uid, dir)
            && !purge(i)) return 0;
    return 1;
}

int fs_empty_trash(void) {
    if (fs_state() != FS_OK) return 0;
    for (int i = 0; i < FS_MAX_RECORDS; i++)
        if (fs_entries[i].type && in_trash(&fs_entries[i], 0) && !purge(i)) return 0;
    return 1;
}

int fs_revert(uint32_t version) {
    int from = fs_state() == FS_OK ? fs_slot(version) : -1;
    if (from < 0 || fs_entries[from].type != FS_VERSION) return 0;
    uint32_t file = fs_entries[from].parent;
    if (!fs_get(file)) return 0;
    int to = fs_slot(file), copy = fs_new_slot(version);
    if (copy < 0 || !fs_entries[from].type) return 0;

    // порядок записи такой, что при сбое обе версии остаются на диске
    uint32_t number = fs_next_number();
    fs_entries[copy] = (fs_entry_t){.uid = number, .parent = file, .type = FS_VERSION,
                                    .first = fs_entries[to].first, .size = fs_entries[to].size,
                                    .order = number, .time = fs_entries[to].time};
    if (!fs_save_entry(copy)) return 0;
    fs_entries[to].first = fs_entries[from].first;
    fs_entries[to].size = fs_entries[from].size;
    fs_entries[to].time = clock_now();
    if (!fs_save_entry(to)) return 0;
    fs_entries[from] = (fs_entry_t){0};
    return fs_save_entry(from);
}
