// Простые случайные числа: xorshift, зерно берём из счётчика тактов
#include <stdint.h>
#include "random.h"

int random_below(int n) {
    static uint32_t state;
    if (!state) {
        uint32_t lo, hi;
        __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi));
        state = (lo ^ hi) | 1;
    }
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return (int)(state % (uint32_t)n);
}
