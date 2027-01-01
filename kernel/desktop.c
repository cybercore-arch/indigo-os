// Рабочий стол: панель задач, меню "Пуск", окошки сообщений, курсор
#include "gfx.h"
#include "screens.h"
#include "theme.h"

#define ITEMS 5
#define ITEM_H 34
#define MENU_W 240
#define MENU_X 4

static const char *MENU[ITEMS] = {"Проводник", "Блокнот", "Paint", "О системе", "Выключить"};

typedef enum { DIALOG_NONE, DIALOG_ABOUT, DIALOG_SOON } dialog_t;

static int mouse_x, mouse_y, was_left;
static int menu_open, selected, shut_down;
static dialog_t dialog;
static char typed[61];
static int typed_len;

static int menu_height(void) { return ITEMS * ITEM_H + 8; }
static int menu_top(void) { return gfx_height() - 40 - menu_height(); }
static int dialog_x(void) { return (gfx_width() - 420) / 2; }
static int dialog_y(void) { return (gfx_height() - 200) / 2; }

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
    else dialog = item == 3 ? DIALOG_ABOUT : DIALOG_SOON;
}

static void click(void) {
    int h = gfx_height();
    if (inside(4, h - 35, 108, 31)) { toggle_menu(); return; }
    if (menu_open) {
        if (inside(MENU_X, menu_top(), MENU_W, menu_height())) {
            int item = (mouse_y - menu_top() - 4) / ITEM_H;
            if (item >= 0 && item < ITEMS) run_item(item);
        } else menu_open = 0;
        return;
    }
    // крестик окна или кнопка "ОК"
    if (dialog && (inside(dialog_x() + 388, dialog_y() + 7, 24, 24)
                   || inside(dialog_x() + 160, dialog_y() + 150, 100, 36)))
        dialog = DIALOG_NONE;
}

static void key(int k) {
    if (k == KEY_WIN) { toggle_menu(); return; }
    if (menu_open) {
        if (k == KEY_UP) selected = (selected + ITEMS - 1) % ITEMS;
        if (k == KEY_DOWN) selected = (selected + 1) % ITEMS;
        if (k == KEY_ENTER) run_item(selected);
        if (k == KEY_ESC) menu_open = 0;
    } else if (dialog) {
        if (k == KEY_ENTER || k == KEY_ESC) dialog = DIALOG_NONE;
    } else if (k == KEY_BACKSPACE) {
        if (typed_len) typed[--typed_len] = 0;
    } else if (k >= 32 && k < 127 && typed_len < 40) {
        typed[typed_len++] = (char)k;
        typed[typed_len] = 0;
    }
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
    if (e->left && !was_left) click();
    was_left = e->left;
    return 1;
}

static void draw_window(int x, int y, int w, int h, const char *title) {
    gfx_bevel(x, y, w, h, 0);
    gfx_fill(x + 4, y + 4, w - 8, 30, THEME_ACCENT);
    gfx_text(x + 12, y + 3, title, THEME_LIGHT, 2);
}

static void draw_dialog(void) {
    int x = dialog_x(), y = dialog_y();
    draw_window(x, y, 420, 200, dialog == DIALOG_ABOUT ? "О системе" : "Indigo OS");
    gfx_bevel(x + 388, y + 7, 24, 24, 0);
    gfx_text(x + 392, y + 3, "x", THEME_TEXT, 2);
    if (dialog == DIALOG_ABOUT) {
        gfx_logo(x + 24, y + 48, 48, 2);
        gfx_text(x + 140, y + 56, "Indigo OS 0.2", THEME_TEXT, 2);
        gfx_text(x + 140, y + 96, "Своё ядро на C", THEME_TEXT, 2);
    } else {
        gfx_text(x + 60, y + 78, "Эта программа ещё пишется", THEME_TEXT, 2);
    }
    gfx_bevel(x + 160, y + 150, 100, 36, 0);
    gfx_text(x + 194, y + 152, "ОК", THEME_TEXT, 2);
}

void desktop_draw(void) {
    int w = gfx_width(), h = gfx_height();
    if (shut_down) {
        const char *text = "Теперь питание компьютера можно отключить.";
        gfx_fill(0, 0, w, h, THEME_BLACK);
        gfx_text((w - gfx_text_width(text, 2)) / 2, h / 2 - 16, text, 0xFF9E2C, 2);
        return;
    }
    gfx_fill(0, 0, w, h, THEME_DESKTOP);
    gfx_text(w - gfx_text_width("Indigo OS 0.2", 2) - 16, h - 78, "Indigo OS 0.2", THEME_LIGHT, 2);

    // поле, чтобы проверить клавиатуру
    draw_window(40, 40, 400, 100, "Проверка клавиатуры");
    gfx_fill(52, 84, 376, 44, THEME_LIGHT);
    gfx_text(60, 90, typed, THEME_TEXT, 2);
    gfx_fill(60 + typed_len * 16, 90, 2, 32, THEME_ACCENT);

    if (dialog) draw_dialog();

    gfx_bevel(0, h - 40, w, 40, 0);
    gfx_bevel(4, h - 35, 108, 31, menu_open);
    gfx_logo(11, h - 32, 24, 1);
    gfx_text(42, h - 35, "Пуск", THEME_TEXT, 2);

    if (menu_open) {
        int top = menu_top();
        gfx_bevel(MENU_X, top, MENU_W, menu_height(), 0);
        for (int i = 0; i < ITEMS; i++) {
            int y = top + 4 + i * ITEM_H;
            if (i == selected) gfx_fill(MENU_X + 4, y, MENU_W - 8, ITEM_H, THEME_ACCENT);
            gfx_text(MENU_X + 16, y + 1, MENU[i], i == selected ? THEME_LIGHT : THEME_TEXT, 2);
        }
    }
    cursor_draw(mouse_x, mouse_y);
}
