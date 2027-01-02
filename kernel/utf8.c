#include <stdint.h>
#include "utf8.h"

int utf8_encode(int code, char out[4]) {
    int n = 0;
    if (code < 0x80) {
        out[n++] = (char)code;
    } else if (code < 0x800) {
        out[n++] = (char)(0xC0 | code >> 6);
        out[n++] = (char)(0x80 | (code & 0x3F));
    } else {
        out[n++] = (char)(0xE0 | code >> 12);
        out[n++] = (char)(0x80 | (code >> 6 & 0x3F));
        out[n++] = (char)(0x80 | (code & 0x3F));
    }
    out[n] = 0;
    return n;
}

int utf8_size(char first) {
    uint8_t b = (uint8_t)first;
    return b >= 0xE0 ? 3 : b >= 0xC0 ? 2 : 1;
}

int utf8_chop(char *s) {
    int n = 0;
    while (s[n]) n++;
    while (n && ((uint8_t)s[--n] & 0xC0) == 0x80) {}
    s[n] = 0;
    return n;
}
