#include "gfx.h"
#include "theme.h"

const theme_t THEMES[THEME_COUNT] = {
    {"Индиго", 0x2E1A6E, 0x4B0082, 0x8A72E8},
    {"Море",   0x0E4F6E, 0x005A80, 0x40B0D0},
    {"Лес",    0x1E4D2B, 0x14603A, 0x55B070},
    {"Закат",  0x6E2A3A, 0x9A2848, 0xF08A5A},
    {"Графит", 0x30343A, 0x3C424E, 0x8890A0},
};

const theme_t *theme = &THEMES[0];

void settings_apply(settings_t s) {
    theme = &THEMES[s.theme < THEME_COUNT ? s.theme : 0];
    gfx_set_fonts(s.font < FONT_SET_COUNT ? s.font : 0);
}
