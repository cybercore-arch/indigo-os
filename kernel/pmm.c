#include "pmm.h"

#define MAX_PAGES (1u << 20)                 // до 4 ГБ
void *memset(void *d, int c, size_t n);

static uint8_t used[MAX_PAGES / 8];          // по биту на страницу, 1 - занята
static uint64_t hhdm, limit;

static int is_used(uint64_t p) { return used[p / 8] >> (p % 8) & 1; }

static void mark(uint64_t p, int busy) {
    if (busy) used[p / 8] |= (uint8_t)(1 << p % 8);
    else used[p / 8] &= (uint8_t)~(1 << p % 8);
}

void pmm_init(const struct limine_memmap_response *map, uint64_t hhdm_offset) {
    hhdm = hhdm_offset;
    memset(used, 0xFF, sizeof(used));
    for (uint64_t i = 0; i < map->entry_count; i++) {
        const struct limine_memmap_entry *e = map->entries[i];
        if (e->type != LIMINE_MEMMAP_USABLE) continue;
        for (uint64_t p = e->base / PAGE; p < (e->base + e->length) / PAGE && p < MAX_PAGES; p++) {
            if (p < 256) continue;           // первый мегабайт не трогаем
            mark(p, 0);
            if (p + 1 > limit) limit = p + 1;
        }
    }
}

void *pmm_alloc(size_t pages) {
    size_t run = 0;
    for (uint64_t p = 0; p < limit; p++) {
        run = is_used(p) ? 0 : run + 1;
        if (run < pages) continue;
        uint64_t first = p + 1 - pages;
        for (uint64_t q = first; q <= p; q++) mark(q, 1);
        void *memory = pmm_virtual(first * PAGE);
        memset(memory, 0, pages * PAGE);
        return memory;
    }
    return NULL;
}

void pmm_free(void *memory, size_t pages) {
    uint64_t first = pmm_physical(memory) / PAGE;
    for (size_t i = 0; i < pages; i++) mark(first + i, 0);
}

uint64_t pmm_physical(const void *memory) { return (uint64_t)memory - hhdm; }
void *pmm_virtual(uint64_t physical) { return (void *)(physical + hhdm); }
