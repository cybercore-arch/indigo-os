// Что где лежит на диске:
//   сектор 0          заголовок
//   секторы 1..256    записи о файлах, папках и версиях
//   секторы 257..768  таблица блоков
//   дальше            сами данные, блок равен сектору
#include "fs_internal.h"

#define PER_SECTOR (SECTOR / 4)
#define RECORDS_PER_SECTOR (SECTOR / 128)
#define ENTRY_LBA 1
#define ENTRY_SECTORS (FS_MAX_RECORDS / RECORDS_PER_SECTOR)
#define TABLE_LBA (ENTRY_LBA + ENTRY_SECTORS)
#define TABLE_SECTORS (MAX_BLOCKS / PER_SECTOR)
#define DATA_LBA (TABLE_LBA + TABLE_SECTORS)
#define BLANK_CHECK 2048              // столько секторов должно быть пустыми

_Static_assert(sizeof(fs_entry_t) == 128, "размер записи на диске");

static const char MAGIC[8] = {'I', 'N', 'D', 'I', 'G', 'O', 'F', '2'};

static struct {
    char magic[8];
    uint32_t blocks, next_number;
    uint8_t unused[SECTOR - 16];
} super;

fs_entry_t fs_entries[FS_MAX_RECORDS];
uint32_t fs_table[MAX_BLOCKS];
uint32_t fs_blocks;
static uint8_t dirty[TABLE_SECTORS];
static fs_status status = FS_NO_DISK;

uint32_t fs_next_number(void) {
    uint32_t n = super.next_number++;
    disk_write(0, &super, 1);
    return n;
}

void fs_set_block(uint32_t block, uint32_t value) {
    fs_table[block] = value;
    dirty[block / PER_SECTOR] = 1;
}

int fs_save_table(void) {
    for (int s = 0; s < TABLE_SECTORS; s++) {
        if (!dirty[s]) continue;
        if (!disk_write(TABLE_LBA + s, &fs_table[s * PER_SECTOR], 1)) return 0;
        dirty[s] = 0;
    }
    return 1;
}

int fs_save_entry(int slot) {
    int first = slot / RECORDS_PER_SECTOR * RECORDS_PER_SECTOR;
    return disk_write(ENTRY_LBA + slot / RECORDS_PER_SECTOR, &fs_entries[first], 1);
}

int fs_data_read(uint32_t block, void *buf) {
    return block && block < fs_blocks && disk_read(DATA_LBA + block, buf, 1);
}

int fs_data_write(uint32_t block, const void *buf) { return disk_write(DATA_LBA + block, buf, 1); }

// повреждённая цепочка не должна увести за пределы таблицы или зациклить
void fs_free_chain(uint32_t block) {
    while (block && block < fs_blocks && fs_table[block]) {
        uint32_t next = fs_table[block];
        fs_set_block(block, 0);
        block = next;
    }
}

// После сбоя питания: убираем версию, повторяющую сам файл, и потерянные блоки
static int repair(void) {
    static uint8_t used[MAX_BLOCKS];
    for (int i = 0; i < FS_MAX_RECORDS; i++) {
        fs_entry_t *v = &fs_entries[i];
        if (v->type != FS_VERSION) continue;
        int owner = fs_slot(v->parent);
        if (owner >= 0 && fs_entries[owner].first != v->first) continue;
        *v = (fs_entry_t){0};
        if (!fs_save_entry(i)) return 0;
    }
    for (uint32_t b = 0; b < fs_blocks; b++) used[b] = 0;
    for (int i = 0; i < FS_MAX_RECORDS; i++) {
        if (!fs_entries[i].type) continue;
        for (uint32_t b = fs_entries[i].first; b && b < fs_blocks && !used[b]; b = fs_table[b])
            used[b] = 1;
    }
    for (uint32_t b = 1; b < fs_blocks; b++)
        if (fs_table[b] && !used[b]) fs_set_block(b, 0);
    return fs_save_table();
}

static int format(uint32_t sectors) {
    for (int i = 0; i < FS_MAX_RECORDS; i++) fs_entries[i] = (fs_entry_t){0};
    for (int i = 0; i < MAX_BLOCKS; i++) fs_table[i] = 0;
    for (int i = 0; i < TABLE_SECTORS; i++) dirty[i] = 1;
    for (int i = 0; i < 8; i++) super.magic[i] = MAGIC[i];
    super.blocks = sectors - DATA_LBA < MAX_BLOCKS ? sectors - DATA_LBA : MAX_BLOCKS;
    super.next_number = 1;
    fs_blocks = super.blocks;
    // заголовок пишем последним: прерванная разметка не выглядит готовой
    return fs_save_table() && disk_write(ENTRY_LBA, fs_entries, ENTRY_SECTORS)
        && disk_write(0, &super, 1);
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
    fs_blocks = super.blocks;
    if (!disk_read(ENTRY_LBA, fs_entries, ENTRY_SECTORS)) return FS_ERROR;
    if (!disk_read(TABLE_LBA, fs_table, TABLE_SECTORS)) return FS_ERROR;
    for (int i = 0; i < TABLE_SECTORS; i++) dirty[i] = 0;
    for (int i = 0; i < FS_MAX_RECORDS; i++) fs_entries[i].name[FS_NAME - 1] = 0;
    return repair() ? FS_OK : FS_ERROR;
}

fs_status fs_mount(void) { return status = mount(); }
fs_status fs_state(void) { return status; }
