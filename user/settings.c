// Настройки: цвет, обои, шрифт, пароль и новые пользователи
#include <stddef.h>
#include "app.h"
#include "field.h"
#include "gfx.h"
#include "keys.h"
#include "sys.h"
#include "theme.h"
#include "ui.h"

#define W 520
#define H 330

static const char *WALLPAPERS[WALLPAPER_COUNT] = {"Ровный", "Переход", "Капли", "Полосы", "Клетка"};
static const char *FONT_NAMES[FONT_SET_COUNT] = {"Пиксельный", "Гладкий", "Терминал"};

static enum { FORM_NONE, FORM_PASSWORD, FORM_USER } form;
static char first[FIELD_SIZE], second[FIELD_SIZE];
static int focus;
static const char *message = "";

static void show_form(int which) {
    form = which;
    first[0] = second[0] = 0;
    focus = 0;
    message = "";
}

static void submit(void) {
    if (form == FORM_PASSWORD) {
        int ok = sys_set_password(first, second);
        show_form(ok ? FORM_NONE : FORM_PASSWORD);
        message = ok ? "Пароль изменён" : "Старый пароль не подошёл";
    } else if (form == FORM_USER) {
        int ok = sys_add_user(first, second);
        if (ok) show_form(FORM_NONE);
        message = ok ? "Пользователь создан" : "Не получилось: имя занято или пустое";
    }
}

static void click(int x, int y, int button) {
    if (button != 1) return;
    settings_t s = sys_settings();
    for (int i = 0; i < 5; i++) {
        if (ui_hit(x, y, 10 + i * 101, 30, 96)) { s.theme = (uint8_t)i; sys_set_settings(s); }
        if (ui_hit(x, y, 10 + i * 101, 90, 96)) { s.wallpaper = (uint8_t)i; sys_set_settings(s); }
    }
    for (int i = 0; i < FONT_SET_COUNT; i++)
        if (ui_hit(x, y, 10 + i * 130, 150, 124)) { s.font = (uint8_t)i; sys_set_settings(s); }
    if (ui_hit(x, y, 10, 190, 180)) show_form(FORM_PASSWORD);
    if (ui_hit(x, y, 200, 190, 200)) show_form(FORM_USER);
    if (form == FORM_NONE) return;
    if (y >= 230 && y < 258) focus = 0;
    if (y >= 264 && y < 292) focus = 1;
    if (ui_hit(x, y, 420, 264, 90)) submit();
}

static void key(int k) {
    if (form == FORM_NONE) return;
    if (k == KEY_ESC) show_form(FORM_NONE);
    else if (k == '\t') focus = !focus;
    else if (k == KEY_ENTER) {
        if (focus == 0) focus = 1;
        else submit();
    } else field_key(focus ? second : first, k);
}

static void draw(int ox, int oy) {
    settings_t s = sys_settings();
    gfx_text(ox + 10, oy + 8, "Цвет", THEME_TEXT, FONT_SMALL);
    gfx_text(ox + 10, oy + 68, "Обои", THEME_TEXT, FONT_SMALL);
    gfx_text(ox + 10, oy + 128, "Шрифт", THEME_TEXT, FONT_SMALL);
    for (int i = 0; i < THEME_COUNT; i++) {
        ui_button(ox + 10 + i * 101, oy + 30, 96, THEMES[i].name, s.theme == i);
        gfx_fill(ox + 16 + i * 101, oy + 53, 84, 2, THEMES[i].accent2);
    }
    for (int i = 0; i < WALLPAPER_COUNT; i++)
        ui_button(ox + 10 + i * 101, oy + 90, 96, WALLPAPERS[i], s.wallpaper == i);
    for (int i = 0; i < FONT_SET_COUNT; i++)
        ui_button(ox + 10 + i * 130, oy + 150, 124, FONT_NAMES[i], s.font == i);
    ui_button(ox + 10, oy + 190, 180, "Сменить пароль", form == FORM_PASSWORD);
    ui_button(ox + 200, oy + 190, 200, "Новый пользователь", form == FORM_USER);

    if (form != FORM_NONE) {
        gfx_text(ox + 10, oy + 236, form == FORM_USER ? "Имя" : "Старый пароль", THEME_TEXT, FONT_SMALL);
        gfx_text(ox + 10, oy + 270, form == FORM_USER ? "Пароль" : "Новый пароль", THEME_TEXT, FONT_SMALL);
        field_draw(ox + 130, oy + 230, 280, first, focus == 0, form == FORM_PASSWORD);
        field_draw(ox + 130, oy + 264, 280, second, focus == 1, 1);
        ui_button(ox + 420, oy + 264, 90, "Готово", 0);
    }
    gfx_text(ox + 10, oy + 306, message, THEME_TEXT, FONT_SMALL);
}

static void open(void) { show_form(FORM_NONE); }

const app_t app = {
    .title = "Настройки", .width = W, .height = H,
    .start_x = 250, .start_y = 100,
    .open = open, .draw = draw, .click = click, .key = key,
};
