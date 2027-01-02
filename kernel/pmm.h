// Физическая память: выдаём и забираем страницы по 4 КБ
#pragma once
#include <limine.h>
#include <stddef.h>
#include <stdint.h>

#define PAGE 4096

void pmm_init(const struct limine_memmap_response *map, uint64_t hhdm_offset);
void *pmm_alloc(size_t pages);          // подряд, обнулённые; NULL, если памяти нет
void pmm_free(void *memory, size_t pages);
uint64_t pmm_physical(const void *memory);
void *pmm_virtual(uint64_t physical);
