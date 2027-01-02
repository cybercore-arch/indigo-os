#include <stddef.h>
#include "pmm.h"
#include "vmm.h"

#define PRESENT 1
#define WRITE 2
#define USER 4
#define ADDRESS 0x000FFFFFFFFFF000ull

static uint64_t kernel_root;

void vmm_init(void) { __asm__ volatile("mov %%cr3, %0" : "=r"(kernel_root)); }

uint64_t *vmm_create(void) {
    uint64_t *space = pmm_alloc(1);
    if (!space) return NULL;
    const uint64_t *kernel = pmm_virtual(kernel_root & ADDRESS);
    for (int i = 256; i < 512; i++) space[i] = kernel[i];
    return space;
}

// level 4 - корень, level 1 - таблица, указывающая на сами страницы
static void destroy(uint64_t *table, int level, int entries) {
    for (int i = 0; i < entries; i++) {
        if (!(table[i] & PRESENT)) continue;
        uint64_t *next = pmm_virtual(table[i] & ADDRESS);
        if (level > 1) destroy(next, level - 1, 512);
        else pmm_free(next, 1);
    }
    pmm_free(table, 1);
}

void vmm_destroy(uint64_t *space) { destroy(space, 4, 256); }

static uint64_t *walk(const uint64_t *space, uint64_t address, int create) {
    uint64_t *table = (uint64_t *)space;
    for (int level = 3; level > 0; level--) {
        uint64_t *entry = &table[address >> (12 + 9 * level) & 511];
        if (!(*entry & PRESENT)) {
            void *page = create ? pmm_alloc(1) : NULL;
            if (!page) return NULL;
            *entry = pmm_physical(page) | PRESENT | WRITE | USER;
        }
        table = pmm_virtual(*entry & ADDRESS);
    }
    return &table[address >> 12 & 511];
}

uint8_t *vmm_map(uint64_t *space, uint64_t address) {
    if (address >= USER_TOP) return NULL;
    uint64_t *entry = walk(space, address, 1);
    if (!entry) return NULL;
    if (!(*entry & PRESENT)) {
        void *page = pmm_alloc(1);
        if (!page) return NULL;
        *entry = pmm_physical(page) | PRESENT | WRITE | USER;
    }
    return pmm_virtual(*entry & ADDRESS);
}

void vmm_switch(const uint64_t *space) {
    uint64_t root = space ? pmm_physical(space) : kernel_root;
    __asm__ volatile("mov %0, %%cr3" : : "r"(root) : "memory");
}

int vmm_user_ok(const uint64_t *space, uint64_t address, uint64_t size) {
    if (address >= USER_TOP || size > USER_TOP - address) return 0;
    for (uint64_t a = address & ~(uint64_t)(PAGE - 1); a < address + size; a += PAGE) {
        const uint64_t *entry = walk(space, a, 0);
        if (!entry || !(*entry & PRESENT) || !(*entry & USER)) return 0;
    }
    return 1;
}
