#include "gfx.h"
#include "screen.h"

#define MAX_W 1920
#define MAX_H 1080

static uint32_t back[MAX_W * MAX_H];
static uint8_t *screen;
static int width, height, pitch;

void screen_init(void *framebuffer, int w, int h, int pitch_bytes) {
    screen = framebuffer;
    width = w > MAX_W ? MAX_W : w;
    height = h > MAX_H ? MAX_H : h;
    pitch = pitch_bytes;
    gfx_target(back, width, height);
}

void screen_present(void) {
    for (int y = 0; y < height; y++) {
        uint32_t *line = (uint32_t *)(screen + (uint64_t)y * pitch);
        for (int x = 0; x < width; x++) line[x] = back[y * width + x];
    }
}
