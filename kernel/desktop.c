// Рабочий стол: значки, меню "Пуск", панель задач, курсор
#include "gfx.h"
#include "notice.h"
#include "layout.h"
#include "screens.h"
#include "theme.h"
#include "version.h"
#include "wm.h"

#define ITEMS 6
#define ITEM_H 34
#define MENU_W 240
#define MENU_X 4
#define ICONS 5
#define ICON_STEP 92

static const char *MENU[ITEMS] = {"Проводник", "Сапёр", "Paint", "Блокнот", "О системе", "Выключить"};
static const app_id MENU_APP[ITEMS - 1] = {APP_FILES, APP_MINES, APP_PAINT, APP_NOTES, APP_ABOUT};

static int mouse_x, mouse_y, was_left, was_right;
static int menu_open, selected, shut_down;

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
    if (item == ITEMS - 1) shut_down = 1;
    else wm_open(MENU_APP[item]);
}

static void click(int button) {
    if (notice_click()) return;
    if (button == 1 && inside(4, gfx_height() - 35, 108, 31)) { toggle_menu(); return; }
    if (button == 1 && inside(gfx_width() - 52, gfx_height() - 35, 48, 31)) { layout_toggle(); return; }
    if (menu_open) {
        if (inside(MENU_X, menu_top() + 4, MENU_W, ITEMS * ITEM_H)) {
            if (button == 1) run_item((mouse_y - menu_top() - 4) / ITEM_H);
        } else menu_open = 0;
        return;
    }
    if (wm_mouse_down(mouse_x, mouse_y, button)) return;
    if (button != 1) return;
    for (int i = 0; i < ICONS; i++)                  // значки рабочего стола
        if (inside(8, 12 + i * ICON_STEP, 96, 80)) wm_open(MENU_APP[i]);
}

static void key(int k) {
    if (k == KEY_LAYOUT) return;                     // только перерисовать значок
    if (k == KEY_WIN) { toggle_menu(); return; }
    if (!menu_open) { wm_key(k); return; }
    if (k == KEY_UP) selected = (selected + ITEMS - 1) % ITEMS;
    if (k == KEY_DOWN) selected = (selected + 1) % ITEMS;
    if (k == KEY_ENTER) run_item(selected);
    if (k == KEY_ESC) menu_open = 0;
}

int desktop_handle(const event_t *e) {
    if (shut_down) return 0;
    if (e->type == EVENT_KEY) { key(e->key); return 1; }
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

static void draw_icon(int i, int x, int y) {
    if (i == 0) {                                    // папка
        gfx_fill(x - 22, y + 6, 18, 8, 0xFFD21E);
        gfx_fill(x - 22, y + 12, 44, 30, 0xFFD21E);
    } else if (i == 1) {                             // мина
        gfx_fill(x - 12, y + 12, 24, 24, THEME_BLACK);
        gfx_fill(x - 22, y + 22, 44, 4, THEME_BLACK);
        gfx_fill(x - 2, y + 2, 4, 44, THEME_BLACK);
        gfx_fill(x - 7, y + 17, 6, 6, THEME_LIGHT);
    } else if (i == 2) {                             // палитра
        gfx_bevel(x - 22, y + 4, 44, 38, 0);
        gfx_fill(x - 14, y + 12, 10, 10, 0xD81E1E);
        gfx_fill(x + 4, y + 12, 10, 10, 0x2050D8);
        gfx_fill(x - 5, y + 27, 10, 10, 0x1E9E3C);
    } else if (i == 3) {                             // листок
        gfx_fill(x - 17, y + 2, 34, 44, THEME_LIGHT);
        for (int l = 0; l < 5; l++) gfx_fill(x - 11, y + 10 + l * 7, 22, 2, THEME_ACCENT);
    } else {
        gfx_logo(x - 24, y, 48, 1);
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
    gfx_fill(0, 0, w, h, THEME_DESKTOP);
    gfx_text(w - gfx_text_width(OS_NAME, FONT_BIG) - 16, h - 78, OS_NAME, THEME_LIGHT, FONT_BIG);
    for (int i = 0; i < ICONS; i++) {
        int y = 12 + i * ICON_STEP;
        draw_icon(i, 56, y);
        gfx_text_center(8, y + 56, 96, MENU[i], THEME_LIGHT, FONT_SMALL);
    }

    wm_draw_windows();

    gfx_bevel(0, h - 40, w, 40, 0);
    gfx_bevel(4, h - 35, 108, 31, menu_open);
    gfx_logo(11, h - 32, 24, 1);
    gfx_text(42, h - 35, "Пуск", THEME_TEXT, FONT_BOLD);
    wm_draw_taskbar(120);
    gfx_bevel(w - 52, h - 35, 48, 31, 1);
    gfx_text_center(w - 52, h - 28, 48, layout_is_russian() ? "RU" : "EN", THEME_TEXT, FONT_SMALL);

    if (menu_open) {
        int top = menu_top();
        gfx_bevel(MENU_X, top, MENU_W, menu_height(), 0);
        for (int i = 0; i < ITEMS; i++) {
            int y = top + 4 + i * ITEM_H;
            if (i == selected) gfx_fill(MENU_X + 4, y, MENU_W - 8, ITEM_H, THEME_ACCENT);
            gfx_text(MENU_X + 16, y + 1, MENU[i], i == selected ? THEME_LIGHT : THEME_TEXT, FONT_BIG);
        }
    }
    notice_draw();
    cursor_draw(mouse_x, mouse_y);
}
