// Жёсткий диск: чтение и запись секторами по 512 байт
#pragma once
#include <stdint.h>

#define SECTOR 512

uint32_t disk_init(void);                                   // число секторов, 0 - диска нет
int disk_read(uint32_t lba, void *buf, uint32_t count);     // 1 - получилось
int disk_write(uint32_t lba, const void *buf, uint32_t count);
