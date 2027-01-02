// Проводник: папки и файлы на диске
#include <stddef.h>
#include "app.h"
#include "fs.h"
#include "gfx.h"
#include "input.h"
#include "theme.h"
#include "ui.h"
#include "utf8.h"

#define W 520
#define H 340
#define LIST_Y 66
#define ROW 26
#define VISIBLE 9

static uint32_t dir = FS_ROOT, selected;
static int scroll, renaming, confirm;
static char typed[FS_NAME];
static const char *message = "";
static const fs_entry_t *list[FS_MAX_FILES];

static int refresh(void) {
    if (dir != FS_ROOT && !fs_get(dir)) dir = FS_ROOT;
    int n = fs_list(dir, list, FS_MAX_FILES);
    if (scroll > n - VISIBLE) scroll = n - VISIBLE;
    if (scroll < 0) scroll = 0;
    return n;
}

uint32_t files_current_dir(void) {
    refresh();
    return dir;
}

static void select_entry(uint32_t uid) {
    selected = uid;
    renaming = confirm = 0;
    message = "";
    int n = refresh();
    for (int i = 0; i < n; i++)                      // прокрутить до выбранного
        if (list[i]->uid == uid) {
            if (i < scroll) scroll = i;
            if (i >= scroll + VISIBLE) scroll = i - VISIBLE + 1;
        }
}

static void go(uint32_t to) {
    dir = to;
    scroll = 0;
    select_entry(0);
}

static void go_up(void) {
    const fs_entry_t *here = fs_get(dir);
    if (here) {
        uint32_t child = dir;
        go(here->parent);
        select_entry(child);
    }
}

// картинки узнаём по содержимому, а не по имени: переименование не мешает
static void open_entry(uint32_t uid) {
    const fs_entry_t *e = fs_get(uid);
    if (!e) return;
    if (e->type == FS_DIR) go(uid);
    else if (paint_is_picture(uid)) paint_open_file(uid);
    else notes_open_file(uid);
}

static void create(fs_type type) {
    char name[FS_NAME];
    fs_free_name(dir, type == FS_DIR ? "Папка" : "Файл", type == FS_DIR ? "" : ".txt", name);
    uint32_t uid = fs_create(dir, name, type);
    if (uid) select_entry(uid);
    else message = "Не получилось создать";
}

static void start_rename(void) {
    const fs_entry_t *e = fs_get(selected);
    if (!e) return;
    for (int i = 0; i < FS_NAME; i++) typed[i] = e->name[i];
    renaming = 1;
    confirm = 0;
    message = "Введи имя и нажми Enter";
}

static void delete_selected(void) {
    const fs_entry_t *e = fs_get(selected);
    if (!e) return;
    if (!confirm) {                                   // удаляем только со второго раза
        confirm = 1;
        renaming = 0;
        message = "Нажми ещё раз, чтобы удалить";
        return;
    }
    int folder = e->type == FS_DIR;
    if (fs_delete(selected)) select_entry(0);
    else message = folder ? "Сначала очисти папку" : "Не получилось удалить";
    confirm = 0;
}

static void open(void) {
    renaming = confirm = 0;
    message = "";
}

static void click(int x, int y, int button) {
    if (button != 1 || fs_state() != FS_OK) return;
    int n = refresh();
    if (ui_hit(x, y, 8, 6, 70)) go_up();
    else if (ui_hit(x, y, 84, 6, 90)) create(FS_DIR);
    else if (ui_hit(x, y, 180, 6, 80)) create(FS_FILE);
    else if (ui_hit(x, y, 266, 6, 140)) start_rename();
    else if (ui_hit(x, y, 412, 6, 100)) delete_selected();
    else if (ui_hit(x, y, 416, 306, 46)) scroll -= VISIBLE - 1;
    else if (ui_hit(x, y, 466, 306, 46)) scroll += VISIBLE - 1;
    else if (y >= LIST_Y && y < LIST_Y + VISIBLE * ROW) {
        int i = scroll + (y - LIST_Y) / ROW;
        if (i >= n) select_entry(0);
        else if (list[i]->uid == selected) open_entry(selected);   // второй щелчок
        else select_entry(list[i]->uid);
    }
}

static void type_name(int k) {
    int n = 0;
    while (typed[n]) n++;
    if (k == KEY_ESC) {
        renaming = 0;
        message = "";
    } else if (k == KEY_ENTER) {
        if (fs_rename(selected, typed)) select_entry(selected);
        else message = "Такое имя не подходит или занято";
    } else if (k == KEY_BACKSPACE) {
        utf8_chop(typed);
    } else if (k >= 32 && k != '/' && k != KEY_UP && k != KEY_DOWN && k != KEY_WIN) {
        char c[4];
        int size = utf8_encode(k, c);
        if (n + size < FS_NAME)
            for (int i = 0; i <= size; i++) typed[n + i] = c[i];
    }
}

static void key(int k) {
    if (renaming) { type_name(k); return; }
    int n = refresh(), at = -1;
    for (int i = 0; i < n; i++)
        if (list[i]->uid == selected) at = i;
    if (k == KEY_DOWN && n) select_entry(list[at + 1 < n ? at + 1 : n - 1]->uid);
    else if (k == KEY_UP && n) select_entry(list[at > 0 ? at - 1 : 0]->uid);
    else if (k == KEY_ENTER) open_entry(selected);
    else if (k == KEY_BACKSPACE) go_up();
}

static void draw_entry(const fs_entry_t *e, int x, int y) {
    int active = e->uid == selected;
    uint32_t color = active ? THEME_LIGHT : THEME_TEXT;
    if (active) gfx_fill(x, y, W - 20, ROW, THEME_ACCENT);
    if (e->type == FS_DIR) {
        gfx_fill(x + 6, y + 5, 9, 4, 0xFFD21E);
        gfx_fill(x + 6, y + 8, 20, 13, 0xFFD21E);
    } else {
        gfx_fill(x + 8, y + 4, 15, 19, THEME_SHADOW);
        gfx_fill(x + 9, y + 5, 13, 17, THEME_LIGHT);
    }
    const char *name = active && renaming ? typed : e->name;
    gfx_text(x + 36, y + 4, name, color, FONT_SMALL);
    if (active && renaming) gfx_fill(x + 36 + gfx_text_width(name, FONT_SMALL), y + 5, 2, 16, color);
}

// путь собираем с конца: от текущей папки к корню
static void draw_path(int x, int y) {
    const fs_entry_t *chain[8];
    int depth = 0;
    for (const fs_entry_t *e = fs_get(dir); e && depth < 8; e = fs_get(e->parent)) chain[depth++] = e;
    gfx_text(x, y, "Диск", THEME_TEXT, FONT_SMALL);
    x += gfx_text_width("Диск", FONT_SMALL);
    while (depth--) {
        gfx_text(x, y, " / ", THEME_SHADOW, FONT_SMALL);
        x += gfx_text_width(" / ", FONT_SMALL);
        if (x > W) break;
        gfx_text(x, y, chain[depth]->name, THEME_TEXT, FONT_SMALL);
        x += gfx_text_width(chain[depth]->name, FONT_SMALL);
    }
}

static void draw(int ox, int oy) {
    if (fs_state() != FS_OK) {
        const char *why = fs_state() == FS_NO_DISK ? "Диск не найден (нужен диск на IDE)"
                        : fs_state() == FS_FOREIGN ? "На диске чужие данные, я их не трогаю"
                        : "Ошибка диска";
        gfx_text_center(ox, oy + H / 2 - 8, W, why, THEME_TEXT, FONT_SMALL);
        return;
    }
    int n = refresh();
    ui_button(ox + 8, oy + 6, 70, "Вверх", 0);
    ui_button(ox + 84, oy + 6, 90, "+ Папка", 0);
    ui_button(ox + 180, oy + 6, 80, "+ Файл", 0);
    ui_button(ox + 266, oy + 6, 140, "Переименовать", renaming);
    ui_button(ox + 412, oy + 6, 100, confirm ? "Точно?" : "Удалить", confirm);
    draw_path(ox + 10, oy + 42);

    gfx_fill(ox + 8, oy + LIST_Y - 2, W - 16, VISIBLE * ROW + 4, THEME_LIGHT);
    if (!n) gfx_text_center(ox, oy + LIST_Y + 40, W, "Здесь пока пусто", THEME_SHADOW, FONT_SMALL);
    for (int i = 0; i < VISIBLE && scroll + i < n; i++)
        draw_entry(list[scroll + i], ox + 10, oy + LIST_Y + i * ROW);

    gfx_text(ox + 10, oy + 312, message, THEME_TEXT, FONT_SMALL);
    if (n > VISIBLE) {
        ui_button(ox + 416, oy + 306, 46, "<<", 0);
        ui_button(ox + 466, oy + 306, 46, ">>", 0);
    }
}

const app_t app_files = {
    .title = "Проводник", .width = W, .height = H,
    .start_x = 180, .start_y = 120,
    .open = open, .draw = draw, .click = click, .key = key,
};
