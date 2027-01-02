// Цвета и настройки внешнего вида. Цвета темы меняются на ходу, остальные постоянные.
#pragma once
#include <stdint.h>

#define THEME_FACE    0xC0C0C0
#define THEME_LIGHT   0xFFFFFF
#define THEME_SHADOW  0x808080
#define THEME_SHINE   0xDFDFDF   // полутон на объёмных краях
#define THEME_TEXT    0x000000
#define THEME_BOOT_BG 0xCDC5F0   // лавандовый
#define THEME_BOOT_FG 0x2E1A6E
#define THEME_BLACK   0x000000

#define THEME_COUNT 5
#define WALLPAPER_COUNT 5
#define FONT_SET_COUNT 3

typedef struct { uint8_t theme, wallpaper, font; } settings_t;

typedef struct {
    const char *name;
    uint32_t desktop, accent, accent2;   // accent2 - правый край заголовка окна
} theme_t;

extern const theme_t THEMES[THEME_COUNT];
extern const theme_t *theme;             // выбранная сейчас
void settings_apply(settings_t settings);   // цвета и шрифт (обои рисует стол)
