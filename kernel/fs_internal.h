// Общее для частей IndigoFS, программам это не нужно.
// fs.c - файлы и папки, fs_disk.c - разметка и блоки, fs_history.c - машина времени.
#pragma once
#include "disk.h"
#include "fs.h"

#define MAX_BLOCKS 65536
#define END 0xFFFFFFFFu

extern fs_entry_t fs_entries[FS_MAX_RECORDS];
extern uint32_t fs_table[MAX_BLOCKS];       // 0 свободен, END конец, иначе следующий
extern uint32_t fs_blocks;

uint32_t fs_next_number(void);              // для uid и order
void fs_set_block(uint32_t block, uint32_t value);
int fs_save_table(void);
int fs_save_entry(int slot);
int fs_data_read(uint32_t block, void *buf);
int fs_data_write(uint32_t block, const void *buf);
void fs_free_chain(uint32_t block);

int fs_slot(uint32_t uid);                  // -1, если такой записи нет
int fs_alive(const fs_entry_t *e);          // ни сам, ни папки выше не в корзине
int fs_name_taken(uint32_t dir, const char *name);
int fs_new_slot(uint32_t keep);             // освободит самое старое, если надо
int fs_make_space(uint32_t blocks, uint32_t keep);   // keep - запись, которую не трогать
