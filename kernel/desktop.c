// Рабочий стол: обои, меню "Пуск", панель задач, курсор
#include "clock.h"
#include "gfx.h"
#include "hotkeys.h"
#include "login.h"
#include "session.h"
#include "wallpaper.h"
#include "notice.h"
#include "layout.h"
#include "screens.h"
#include "theme.h"
#include "version.h"
#include "wm.h"

#define APPS 7
#define ITEMS (APPS + 2)
#define ITEM_LOGOUT APPS
#define ITEM_OFF (APPS + 1)
#define ITEM_H 38
#define MENU_W 280
#define MENU_X 4
#define STRIPE 30                    // цветная полоска слева в меню
#define TRAY_W 124

static const char *MENU[ITEMS] = {"Консоль", "Проводник", "Сапёр", "Paint", "Блокнот", "О системе", "Настройки",
                                  "Сменить пользователя", "Выключить"};
static const app_id MENU_APP[APPS] = {APP_TERMINAL, APP_FILES, APP_MINES, APP_PAINT, APP_NOTES, APP_ABOUT,
                                       APP_SETTINGS};

static uint32_t shown_minute;
static int mouse_x, mouse_y, was_left, was_right;
static int menu_open, selected, help_open, shut_down;

static int menu_height(void) { return ITEMS * ITEM_H + 8; }
static int menu_top(void) { return gfx_height() - 40 - menu_height(); }

static int inside(int x, int y, int w, int h) {
    return mouse_x >= x && mouse_x < x + w && mouse_y >= y && mouse_y < y + h;
}

void desktop_init(void) {
    mouse_x = gfx_width() / 2;
    mouse_y = gfx_height() / 2;
}

static void toggle_menu(void) {
    menu_open = !menu_open;
    selected = 0;
}

static void run_item(int item) {
    menu_open = 0;
    if (item == ITEM_OFF) shut_down = 1;
    else if (item == ITEM_LOGOUT) session_end();
    else wm_open(MENU_APP[item]);
}

static void click(int button) {
    if (login_needed()) {
        if (button == 1) login_click(mouse_x, mouse_y);
        return;
    }
    if (notice_click()) return;
    if (help_open) { help_open = 0; return; }   // щелчок закрывает подсказку
    if (button == 1 && inside(4, gfx_height() - 35, 108, 31)) { toggle_menu(); return; }
    if (button == 1 && inside(gfx_width() - TRAY_W + 2, gfx_height() - 35, 48, 31)) { layout_toggle(); return; }
    if (menu_open) {
        if (inside(MENU_X, menu_top() + 4, MENU_W, ITEMS * ITEM_H)) {
            if (button == 1) run_item((mouse_y - menu_top() - 4) / ITEM_H);
        } else menu_open = 0;
        return;
    }
    wm_mouse_down(mouse_x, mouse_y, button);
}

static void key(int k) {
    if (k == KEY_LAYOUT) return;                     // только перерисовать значок
    if (login_needed()) { login_key(k); return; }
    if (k == KEY_WIN) { toggle_menu(); return; }
    if (help_open && k == KEY_ESC) { help_open = 0; return; }
    if (!menu_open) { wm_key(k); return; }
    if (k == KEY_UP) selected = (selected + ITEMS - 1) % ITEMS;
    if (k == KEY_DOWN) selected = (selected + 1) % ITEMS;
    if (k == KEY_ENTER) run_item(selected);
    if (k == KEY_ESC) menu_open = 0;
}

static void hotkey(int code, int shift) {
    if (login_needed()) return;
    hotkey_action action = hotkey_press(code, shift);
    menu_open = 0;
    help_open = action == HOTKEY_HELP && !help_open;
    if (action == HOTKEY_MENU) toggle_menu();
    if (action == HOTKEY_LOGOUT) session_end();
}

int desktop_handle(const event_t *e) {
    if (shut_down) return 0;
    if (e->type == EVENT_KEY) { key(e->key); return 1; }
    if (e->type == EVENT_HOTKEY) { hotkey(e->key, e->shift); return 1; }
    if (e->type != EVENT_MOUSE) return 0;

    mouse_x += e->dx;
    mouse_y += e->dy;
    if (mouse_x < 0) mouse_x = 0;
    if (mouse_y < 0) mouse_y = 0;
    if (mouse_x >= gfx_width()) mouse_x = gfx_width() - 1;
    if (mouse_y >= gfx_height()) mouse_y = gfx_height() - 1;

    if (menu_open && inside(MENU_X, menu_top() + 4, MENU_W, ITEMS * ITEM_H))
        selected = (mouse_y - menu_top() - 4) / ITEM_H;

    if (e->left && !was_left) click(1);
    else if (e->left) wm_mouse_drag(mouse_x, mouse_y);
    else if (was_left) wm_mouse_up();
    if (e->right && !was_right) click(2);
    was_left = e->left;
    was_right = e->right;
    return 1;
}

int desktop_tick(void) {
    uint32_t minute = clock_now() >> 6;              // время без секунд
    if (minute == shown_minute) return 0;
    shown_minute = minute;
    return 1;
}

static void draw_tray(int w, int h) {
    uint32_t now = clock_now();
    char time[] = {(char)('0' + CLOCK_HOUR(now) / 10), (char)('0' + CLOCK_HOUR(now) % 10), ':',
                   (char)('0' + CLOCK_MINUTE(now) / 10), (char)('0' + CLOCK_MINUTE(now) % 10), 0};
    gfx_sunken(w - TRAY_W, h - 35, TRAY_W - 4, 31, THEME_FACE);
    gfx_text_center(w - TRAY_W + 2, h - 27, 48, layout_is_russian() ? "RU" : "EN", THEME_TEXT, FONT_SMALL);
    gfx_text_center(w - 70, h - 27, 62, time, THEME_TEXT, FONT_SMALL);
}

static void draw_menu(void) {
    int top = menu_top();
    gfx_bevel(MENU_X, top, MENU_W, menu_height(), 0);
    gfx_gradient(MENU_X + 3, top + 3, STRIPE, menu_height() - 6, theme->accent, theme->accent2);
    gfx_logo(MENU_X + 6, top + menu_height() - 32, 24, 1);
    for (int i = 0; i < ITEMS; i++) {
        int y = top + 4 + i * ITEM_H, x = MENU_X + STRIPE + 6;
        if (i == selected) gfx_fill(x - 2, y, MENU_W - STRIPE - 8, ITEM_H, theme->accent);
        gfx_icon(x + 4, y + 3, i == ITEM_OFF ? ICON_POWER
                 : i == ITEM_LOGOUT ? ICON_ABOUT : wm_icon(MENU_APP[i]), 32);
        gfx_text(x + 46, y + 4, MENU[i], i == selected ? THEME_LIGHT : THEME_TEXT, FONT_BIG);
    }
}

void desktop_draw(void) {
    int w = gfx_width(), h = gfx_height();
    if (shut_down) {
        const char *text = "Теперь питание компьютера можно отключить.";
        gfx_fill(0, 0, w, h, THEME_BLACK);
        gfx_text_center(0, h / 2 - 16, w, text, 0xFF9E2C, FONT_BIG);
        return;
    }
    if (login_needed()) {
        menu_open = 0;
        login_draw();
        cursor_draw(mouse_x, mouse_y);
        return;
    }
    wallpaper_draw(session_settings().wallpaper);
    gfx_text(w - gfx_text_width(OS_NAME, FONT_BIG) - 16, h - 78, OS_NAME, THEME_LIGHT, FONT_BIG);
    if (wm_empty()) hotkeys_draw_help();
    wm_draw_windows();
    if (help_open) hotkeys_draw_help();

    gfx_bevel(0, h - 40, w, 40, 0);
    gfx_bevel(4, h - 35, 108, 31, menu_open);
    gfx_logo(11, h - 32, 24, 1);
    gfx_text(44, h - 35, "Пуск", THEME_TEXT, FONT_BOLD);
    wm_draw_taskbar(120, w - TRAY_W - 124);
    draw_tray(w, h);
    if (menu_open) draw_menu();
    notice_draw();
    cursor_draw(mouse_x, mouse_y);
}
