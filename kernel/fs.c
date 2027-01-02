// Что где лежит на диске:
//   сектор 0         заголовок
//   секторы 1..32    записи о файлах и папках
//   секторы 33..544  таблица блоков: 0 свободен, иначе номер следующего
//   дальше           сами данные, блок равен сектору
#include <stddef.h>
#include "disk.h"
#include "fs.h"

#define MAX_BLOCKS 65536
#define END 0xFFFFFFFFu
#define PER_SECTOR (SECTOR / 4)
#define ENTRY_LBA 1
#define ENTRY_SECTORS (FS_MAX_FILES * 64 / SECTOR)
#define TABLE_LBA (ENTRY_LBA + ENTRY_SECTORS)
#define TABLE_SECTORS (MAX_BLOCKS / PER_SECTOR)
#define DATA_LBA (TABLE_LBA + TABLE_SECTORS)
#define BLANK_CHECK 2048              // столько секторов должно быть пустыми

static const char MAGIC[8] = "INDIGOF1";

static struct {
    char magic[8];
    uint32_t blocks, next_uid;
    uint8_t unused[SECTOR - 16];
} super;

static fs_entry_t entries[FS_MAX_FILES];
static uint32_t table[MAX_BLOCKS];
static uint8_t dirty[TABLE_SECTORS];
static fs_status status = FS_NO_DISK;

static int length(const char *s) {
    int n = 0;
    while (s[n]) n++;
    return n;
}

static int compare(const char *a, const char *b) {
    while (*a && *a == *b) a++, b++;
    return (uint8_t)*a - (uint8_t)*b;
}

static void set_block(uint32_t i, uint32_t value) {
    table[i] = value;
    dirty[i / PER_SECTOR] = 1;
}

static int save_table(void) {
    for (int s = 0; s < TABLE_SECTORS; s++) {
        if (!dirty[s]) continue;
        if (!disk_write(TABLE_LBA + s, &table[s * PER_SECTOR], 1)) return 0;
        dirty[s] = 0;
    }
    return 1;
}

static int save_entry(int slot) {
    int first = slot / 8 * 8;
    return disk_write(ENTRY_LBA + slot / 8, &entries[first], 1);
}

static int save_super(void) { return disk_write(0, &super, 1); }

static int format(uint32_t sectors) {
    for (int i = 0; i < FS_MAX_FILES; i++) entries[i] = (fs_entry_t){0};
    for (int i = 0; i < MAX_BLOCKS; i++) table[i] = 0;
    for (int i = 0; i < TABLE_SECTORS; i++) dirty[i] = 1;
    for (int i = 0; i < 8; i++) super.magic[i] = MAGIC[i];
    super.blocks = sectors - DATA_LBA < MAX_BLOCKS ? sectors - DATA_LBA : MAX_BLOCKS;
    super.next_uid = 1;
    // заголовок пишем последним: прерванная разметка не выглядит готовой
    return save_table() && disk_write(ENTRY_LBA, entries, ENTRY_SECTORS) && save_super();
}

static int is_blank(uint32_t sectors) {
    static uint8_t buf[SECTOR];
    for (uint32_t s = 0; s < BLANK_CHECK && s < sectors; s++) {
        if (!disk_read(s, buf, 1)) return 0;
        for (int i = 0; i < SECTOR; i++)
            if (buf[i]) return 0;
    }
    return 1;
}

static fs_status mount(void) {
    uint32_t sectors = disk_init();
    if (sectors <= BLANK_CHECK) return FS_NO_DISK;
    if (!disk_read(0, &super, 1)) return FS_ERROR;
    for (int i = 0; i < 8; i++)
        if (super.magic[i] != MAGIC[i]) {
            if (!is_blank(sectors)) return FS_FOREIGN;
            return format(sectors) ? FS_OK : FS_ERROR;
        }
    if (super.blocks > MAX_BLOCKS || super.blocks > sectors - DATA_LBA) return FS_ERROR;
    if (!disk_read(ENTRY_LBA, entries, ENTRY_SECTORS)) return FS_ERROR;
    if (!disk_read(TABLE_LBA, table, TABLE_SECTORS)) return FS_ERROR;
    for (int i = 0; i < TABLE_SECTORS; i++) dirty[i] = 0;
    for (int i = 0; i < FS_MAX_FILES; i++) entries[i].name[FS_NAME - 1] = 0;
    return FS_OK;
}

fs_status fs_mount(void) { return status = mount(); }
fs_status fs_state(void) { return status; }

static int slot_of(uint32_t uid) {
    if (status != FS_OK || uid == FS_ROOT) return -1;
    for (int i = 0; i < FS_MAX_FILES; i++)
        if (entries[i].type && entries[i].uid == uid) return i;
    return -1;
}

const fs_entry_t *fs_get(uint32_t uid) {
    int slot = slot_of(uid);
    return slot < 0 ? NULL : &entries[slot];
}

static int before(const fs_entry_t *a, const fs_entry_t *b) {
    if (a->type != b->type) return a->type == FS_DIR;
    return compare(a->name, b->name) < 0;
}

int fs_list(uint32_t dir, const fs_entry_t **out, int max) {
    int n = 0;
    if (status != FS_OK) return 0;
    for (int i = 0; i < FS_MAX_FILES && n < max; i++) {
        if (!entries[i].type || entries[i].parent != dir) continue;
        int at = n++;
        for (; at > 0 && before(&entries[i], out[at - 1]); at--) out[at] = out[at - 1];
        out[at] = &entries[i];
    }
    return n;
}

static int name_taken(uint32_t dir, const char *name) {
    for (int i = 0; i < FS_MAX_FILES; i++)
        if (entries[i].type && entries[i].parent == dir && !compare(entries[i].name, name)) return 1;
    return 0;
}

static int good_name(const char *name) {
    int n = length(name);
    if (!n || n >= FS_NAME) return 0;
    for (int i = 0; i < n; i++)
        if (name[i] == '/') return 0;
    return 1;
}

static void set_name(fs_entry_t *e, const char *name) {
    int i = 0;
    for (; name[i] && i < FS_NAME - 1; i++) e->name[i] = name[i];
    for (; i < FS_NAME; i++) e->name[i] = 0;
}

uint32_t fs_create(uint32_t dir, const char *name, fs_type type) {
    if (status != FS_OK || !good_name(name) || name_taken(dir, name)) return 0;
    if (dir != FS_ROOT && (!fs_get(dir) || fs_get(dir)->type != FS_DIR)) return 0;
    for (int i = 0; i < FS_MAX_FILES; i++) {
        if (entries[i].type) continue;
        entries[i] = (fs_entry_t){.uid = super.next_uid++, .parent = dir, .type = (uint8_t)type};
        set_name(&entries[i], name);
        if (save_super() && save_entry(i)) return entries[i].uid;
        entries[i].type = 0;
        return 0;
    }
    return 0;
}

int fs_rename(uint32_t uid, const char *name) {
    int slot = slot_of(uid);
    if (slot < 0 || !good_name(name)) return 0;
    if (!compare(entries[slot].name, name)) return 1;
    if (name_taken(entries[slot].parent, name)) return 0;
    set_name(&entries[slot], name);
    return save_entry(slot);
}

// повреждённая цепочка не должна увести за пределы таблицы или зациклить
static void free_chain(uint32_t block) {
    while (block && block < super.blocks && table[block]) {
        uint32_t next = table[block];
        set_block(block, 0);
        block = next;
    }
}

int fs_delete(uint32_t uid) {
    int slot = slot_of(uid);
    if (slot < 0) return 0;
    const fs_entry_t *child;
    if (entries[slot].type == FS_DIR && fs_list(uid, &child, 1)) return 0;
    uint32_t first = entries[slot].first;
    entries[slot] = (fs_entry_t){0};
    if (!save_entry(slot)) return 0;
    free_chain(first);
    return save_table();
}

// Сначала пишем новую копию, потом освобождаем старую: сбой не испортит файл
int fs_write(uint32_t uid, const void *data, uint32_t size) {
    int slot = slot_of(uid);
    if (slot < 0 || entries[slot].type != FS_FILE) return 0;

    uint32_t need = size / SECTOR + (size % SECTOR != 0), have = 0;
    for (uint32_t b = 1; b < super.blocks && have < need; b++)   // блок 0 не используем
        have += !table[b];
    if (have < need) return 0;

    const uint8_t *src = data;
    uint32_t first = 0, last = 0, b = 1;
    for (uint32_t i = 0; i < need; i++) {
        while (table[b]) b++;
        static uint8_t buf[SECTOR];
        for (uint32_t j = 0; j < SECTOR; j++)
            buf[j] = i * SECTOR + j < size ? src[i * SECTOR + j] : 0;
        if (!disk_write(DATA_LBA + b, buf, 1)) { free_chain(first); return 0; }
        set_block(b, END);
        if (last) set_block(last, b);
        else first = b;
        last = b;
    }
    if (!save_table()) return 0;

    uint32_t old = entries[slot].first;
    entries[slot].first = first;
    entries[slot].size = size;
    if (!save_entry(slot)) return 0;
    free_chain(old);
    return save_table();
}

int fs_read(uint32_t uid, void *out, uint32_t max) {
    int slot = slot_of(uid);
    if (slot < 0 || entries[slot].type != FS_FILE) return -1;
    uint32_t size = entries[slot].size < max ? entries[slot].size : max;
    uint32_t block = entries[slot].first, done = 0;
    uint8_t *dst = out;
    while (done < size) {
        static uint8_t buf[SECTOR];
        if (!block || block >= super.blocks || !disk_read(DATA_LBA + block, buf, 1)) return -1;
        for (int j = 0; j < SECTOR && done < size; j++) dst[done++] = buf[j];
        block = table[block];
    }
    return (int)done;
}

void fs_free_name(uint32_t dir, const char *stem, const char *ext, char out[FS_NAME]) {
    for (int number = 1; number <= FS_MAX_FILES + 1; number++) {
        int n = 0;
        for (const char *s = stem; *s && n < FS_NAME - 12; s++) out[n++] = *s;
        if (number > 1) {
            out[n++] = ' ';
            if (number >= 100) out[n++] = (char)('0' + number / 100);
            if (number >= 10) out[n++] = (char)('0' + number / 10 % 10);
            out[n++] = (char)('0' + number % 10);
        }
        for (const char *s = ext; *s && n < FS_NAME - 1; s++) out[n++] = *s;
        out[n] = 0;
        if (!name_taken(dir, out)) return;
    }
}
