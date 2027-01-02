// Адресные пространства: у каждой программы своя нижняя половина, ядро общее
#pragma once
#include <stdint.h>

#define USER_TOP 0x0000800000000000ull

void vmm_init(void);
uint64_t *vmm_create(void);                               // NULL, если памяти нет
void vmm_destroy(uint64_t *space);
// страница программы по адресу address; возвращает, как её видит ядро
uint8_t *vmm_map(uint64_t *space, uint64_t address);
void vmm_switch(const uint64_t *space);                   // NULL - только ядро
// весь ли диапазон принадлежит программе (иначе ядро его не тронет)
int vmm_user_ok(const uint64_t *space, uint64_t address, uint64_t size);
