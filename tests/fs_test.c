// Проверка IndigoFS: вместо диска кусок памяти
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "disk.h"
#include "fs.h"

#define SECTORS 8192
static uint8_t image[SECTORS * SECTOR];

uint32_t disk_init(void) { return SECTORS; }
int disk_read(uint32_t lba, void *buf, uint32_t n) {
    assert(lba + n <= SECTORS);
    memcpy(buf, image + lba * SECTOR, n * SECTOR);
    return 1;
}
int disk_write(uint32_t lba, const void *buf, uint32_t n) {
    assert(lba + n <= SECTORS);
    memcpy(image + lba * SECTOR, buf, n * SECTOR);
    return 1;
}

uint32_t clock_now(void) { return 12345; }

static uint8_t data[SECTORS * SECTOR], back[SECTORS * SECTOR];

int main(void) {
    image[510] = 0x55;                                   // чужой диск не трогаем
    assert(fs_mount() == FS_FOREIGN && !fs_create(FS_ROOT, "x", FS_FILE));
    assert(image[510] == 0x55 && image[0] == 0);

    image[510] = 0;
    assert(fs_mount() == FS_OK);
    uint32_t dir = fs_create(FS_ROOT, "Папка", FS_DIR);
    uint32_t file = fs_create(dir, "a.txt", FS_FILE);
    assert(dir && file && !fs_create(dir, "a.txt", FS_FILE) && !fs_create(dir, "a/b", FS_FILE));
    for (unsigned i = 0; i < sizeof(data); i++) data[i] = (uint8_t)(i * 31 + i / 512);
    assert(fs_write(file, data, 100000));

    assert(fs_mount() == FS_OK);                         // всё переживает перезагрузку
    assert(fs_read(file, back, sizeof(back)) == 100000 && !memcmp(data, back, 100000));
    assert(!fs_write(file, data, sizeof(data)));         // не влезает
    assert(fs_read(file, back, sizeof(back)) == 100000); // старое цело
    assert(fs_rename(file, "b.txt") && !strcmp(fs_get(file)->name, "b.txt"));

    char name[FS_NAME];
    fs_free_name(dir, "b", ".txt", name);
    assert(!strcmp(name, "b 2.txt"));

    // история версий и корзина
    uint32_t note = fs_create(FS_ROOT, "note", FS_FILE);
    const fs_entry_t *list[FS_MAX_RECORDS];
    assert(fs_write(note, "one", 3) && fs_write(note, "second", 6) && fs_write(note, "second", 6));
    assert(fs_versions(note, list, 10) == 1 && list[0]->size == 3);
    assert(fs_revert(list[0]->uid) && fs_read(note, back, 100) == 3 && !memcmp(back, "one", 3));
    assert(fs_versions(note, list, 10) == 1 && list[0]->size == 6);
    assert(fs_delete(dir) && !fs_get(file) && fs_trash(list, 10) == 1);
    assert(fs_delete(note) && fs_create(FS_ROOT, "note", FS_FILE));
    assert(fs_mount() == FS_OK && fs_restore(note) && !strcmp(fs_get(note)->name, "note 2"));
    assert(fs_restore(dir) && fs_read(file, back, sizeof(back)) == 100000);
    assert(!memcmp(data, back, 100000));

    // переполнение диска: старое уступает место, живое не страдает
    for (int i = 0; i < 200; i++) assert(fs_write(note, data + i, 300000));
    assert(fs_read(note, back, sizeof(back)) == 300000 && !memcmp(back, data + 199, 300000));
    assert(fs_versions(note, list, FS_MAX_RECORDS) > 3 && !memcmp(data, back, 0));
    assert(fs_read(file, back, sizeof(back)) == 100000 && !memcmp(data, back, 100000));
    for (int i = 0; i < 3000; i++) assert(fs_write(note, data + i, 10));   // кончаются записи
    assert(fs_empty_trash() && !fs_trash(list, 10));

    // много случайных операций, после каждой проверяем содержимое
    static struct { uint32_t uid, size, seed; } files[40];
    srand(1);
    for (int step = 0; step < 20000; step++) {
        int i = rand() % 40;
        if (!files[i].uid) {
            snprintf(name, sizeof(name), "f%d", i);
            files[i].uid = fs_create(FS_ROOT, name, FS_FILE);
            files[i].size = 0;
            assert(files[i].uid);
        } else if (rand() % 4 == 0) {
            assert(fs_delete(files[i].uid) && !fs_get(files[i].uid));
            if (rand() % 2) assert(fs_restore(files[i].uid));
            else files[i].uid = 0;
        } else if (rand() % 8 == 0) {
            if (fs_versions(files[i].uid, list, FS_MAX_RECORDS)) {
                assert(fs_revert(list[0]->uid));
                int n = fs_read(files[i].uid, back, sizeof(back));
                assert(n >= 0);
                files[i].size = (uint32_t)n;
                for (files[i].seed = 0; files[i].seed < 4000; files[i].seed++)
                    if (!memcmp(back, data + files[i].seed, (size_t)n)) break;
                assert(files[i].seed < 4000);
            }
        } else {
            uint32_t size = (uint32_t)rand() % 200000, seed = (uint32_t)rand() % 1000;
            if (fs_write(files[i].uid, data + seed, size)) files[i].size = size, files[i].seed = seed;
        }
        if (step % 499 == 0) assert(fs_mount() == FS_OK);
        int j = rand() % 40;
        if (files[j].uid) {
            assert(fs_read(files[j].uid, back, sizeof(back)) == (int)files[j].size);
            assert(!memcmp(back, data + files[j].seed, files[j].size));
        }
    }
    assert(fs_read(file, back, sizeof(back)) == 100000 && !memcmp(data, back, 100000));
    puts("IndigoFS: OK");
    return 0;
}
