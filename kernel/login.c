#include "field.h"
#include "fs.h"
#include "gfx.h"
#include "keys.h"
#include "layout.h"
#include "login.h"
#include "session.h"
#include "users.h"

#define W 360
#define ROW 30

static int selected, focus;                // focus: 0 имя, 1 пароль (только при создании)
static char name[FIELD_SIZE], password[FIELD_SIZE];
static const char *message = "";

void login_reset(void) {
    selected = focus = 0;
    name[0] = password[0] = 0;
    message = "";
}

int login_needed(void) { return fs_state() == FS_OK && users_current() < 0; }

static int creating(void) { return users_count() == 0; }
static int height(void) { return creating() ? 240 : 150 + users_count() * ROW; }
static int left(void) { return (gfx_width() - W) / 2; }
static int top(void) { return (gfx_height() - height()) / 2; }

static void submit(void) {
    if (creating()) {
        if (!*name) { message = "Сначала придумай имя"; focus = 0; return; }
        if (focus == 0) { focus = 1; return; }
        selected = users_add(name, password);
        if (selected < 0) { message = "Не получилось: попробуй другое имя"; selected = 0; return; }
    }
    if (users_login(selected, password)) {
        login_reset();
        session_start();
    } else {
        message = "Неверный пароль";
        password[0] = 0;
    }
}

void login_key(int k) {
    message = "";
    if (k == KEY_ENTER) submit();
    else if (creating()) {
        if (k == '\t' || k == KEY_UP || k == KEY_DOWN) focus = !focus;
        else field_key(focus ? password : name, k);
    } else if (k == KEY_UP || k == KEY_DOWN) {
        int n = users_count();
        selected = (selected + (k == KEY_UP ? n - 1 : 1)) % n;
        password[0] = 0;
    } else field_key(password, k);
}

static int inside(int px, int py, int x, int y, int w, int h) {
    return px >= x && px < x + w && py >= y && py < y + h;
}

void login_click(int px, int py) {
    int x = left(), y = top(), bottom = y + height();
    if (inside(px, py, x + W - 130, bottom - 44, 110, 28)) { submit(); return; }
    if (inside(px, py, x + 20, bottom - 44, 48, 28)) { layout_toggle(); return; }
    if (creating()) {
        if (inside(px, py, x + 110, y + 76, 230, 28)) focus = 0;
        if (inside(px, py, x + 110, y + 112, 230, 28)) focus = 1;
    } else if (inside(px, py, x + 20, y + 46, W - 40, users_count() * ROW)) {
        selected = (py - y - 46) / ROW;
        password[0] = 0;
        message = "";
    }
}

void login_draw(void) {
    int x = left(), y = top(), h = height(), bottom = y + h;
    gfx_fill(0, 0, gfx_width(), gfx_height(), theme->desktop);
    gfx_logo((gfx_width() - 96) / 2, y - 120, 48, 2);
    gfx_bevel(x, y, W, h, 0);
    gfx_gradient(x + 4, y + 4, W - 8, 28, theme->accent, theme->accent2);
    gfx_text(x + 12, y + 2, creating() ? "Новый пользователь" : "Вход в Indigo", THEME_LIGHT, FONT_BOLD);

    if (creating()) {
        gfx_text(x + 20, y + 48, "Это первый запуск. Придумай имя и пароль.", THEME_TEXT, FONT_SMALL);
        gfx_text(x + 20, y + 82, "Имя", THEME_TEXT, FONT_SMALL);
        gfx_text(x + 20, y + 118, "Пароль", THEME_TEXT, FONT_SMALL);
        field_draw(x + 110, y + 76, 230, name, focus == 0, 0);
        field_draw(x + 110, y + 112, 230, password, focus == 1, 1);
    } else {
        gfx_sunken(x + 18, y + 44, W - 36, users_count() * ROW + 4, THEME_LIGHT);
        for (int i = 0; i < users_count(); i++) {
            if (i == selected) gfx_fill(x + 20, y + 46 + i * ROW, W - 40, ROW, theme->accent);
            gfx_text(x + 30, y + 53 + i * ROW, users_name(i),
                     i == selected ? THEME_LIGHT : THEME_TEXT, FONT_SMALL);
        }
        int py = y + 58 + users_count() * ROW;
        gfx_text(x + 20, py + 6, "Пароль", THEME_TEXT, FONT_SMALL);
        field_draw(x + 110, py, 230, password, 1, 1);
    }
    gfx_text(x + 20, bottom - 70, message, 0xA00000, FONT_SMALL);
    gfx_bevel(x + 20, bottom - 44, 48, 28, 0);
    gfx_text_center(x + 20, bottom - 38, 48, layout_is_russian() ? "RU" : "EN", THEME_TEXT, FONT_SMALL);
    gfx_bevel(x + W - 130, bottom - 44, 110, 28, 0);
    gfx_text_center(x + W - 130, bottom - 38, 110, creating() ? "Создать" : "Войти", THEME_TEXT, FONT_SMALL);
}
