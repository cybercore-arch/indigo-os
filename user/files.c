// Проводник: папки и файлы на диске, корзина и прошлые версии
#include <stddef.h>
#include "app.h"
#include "clock.h"
#include "fs.h"
#include "gfx.h"
#include "keys.h"
#include "sys.h"
#include "theme.h"
#include "ui.h"
#include "utf8.h"

#define W gfx_width()                 // Проводник занимает всё окно
#define H gfx_height()
#define MIN_W 496
#define MIN_H 310
#define LIST_Y 66
#define ROW 26
#define VISIBLE ((H - LIST_Y - 74) / ROW)  // сколько строк помещается
#define FOOT (LIST_Y + VISIBLE * ROW + 6)   // кнопки под списком

static enum { VIEW_FOLDER, VIEW_TRASH, VIEW_HISTORY } view;
static uint32_t dir = FS_ROOT, selected, history_of;
static int scroll, renaming, confirm;
static char typed[FS_NAME];
static const char *message = "";
static const fs_entry_t *list[FS_MAX_RECORDS];

// заполняет list тем, что сейчас на экране
static int refresh(void) {
    if (dir != FS_ROOT && !fs_get(dir)) dir = FS_ROOT;
    if (view == VIEW_HISTORY && !fs_get(history_of)) view = VIEW_FOLDER;
    int n = view == VIEW_TRASH ? fs_trash(list, FS_MAX_RECORDS)
          : view == VIEW_HISTORY ? fs_versions(history_of, list, FS_MAX_RECORDS)
          : fs_list(dir, list, FS_MAX_RECORDS);
    if (scroll > n - VISIBLE) scroll = n - VISIBLE;
    if (scroll < 0) scroll = 0;
    return n;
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

static void show(int what) {
    view = what;
    scroll = 0;
    select_entry(0);
}

static void go(uint32_t to) {
    dir = to;
    sys_set_dir(to);
    show(VIEW_FOLDER);
}

static void go_up(void) {
    uint32_t back = view == VIEW_HISTORY ? history_of : dir;
    if (view != VIEW_FOLDER) {
        show(VIEW_FOLDER);
        if (back == history_of) select_entry(back);
        return;
    }
    const fs_entry_t *here = fs_get(dir);
    if (here) {
        go(here->parent);
        select_entry(back);
    }
}

static int is_picture(uint32_t uid) {
    char head[4];
    return fs_read(uid, head, 4) == 4
        && head[0] == 'I' && head[1] == 'P' && head[2] == 'I' && head[3] == 'C';
}

// картинки узнаём по содержимому, а не по имени: переименование не мешает
static void open_entry(uint32_t uid) {
    const fs_entry_t *e = fs_get(uid);
    if (!e) return;
    if (e->type == FS_DIR) go(uid);
    else sys_launch(is_picture(uid) ? APP_PAINT : APP_NOTES, uid);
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
    message = "Введи имя и нажми Enter";
}

static void delete_selected(void) {
    if (!fs_get(selected)) return;
    if (fs_delete(selected)) {
        select_entry(0);
        message = "Убрано в корзину";
    } else message = "Не получилось удалить";
}

static void restore_selected(void) {
    if (!selected) return;
    if (fs_restore(selected)) {
        select_entry(0);
        message = "Восстановлено";
    } else message = "Не получилось восстановить";
}

static void empty_trash(void) {
    if (!confirm) {                                   // это уже насовсем: переспрашиваем
        confirm = 1;
        message = "Нажми ещё раз: вернуть будет нельзя";
        return;
    }
    message = fs_empty_trash() ? "Корзина пуста" : "Не получилось очистить";
    confirm = 0;
}

static void show_history(void) {
    const fs_entry_t *e = fs_get(selected);
    if (!e || e->type != FS_FILE) { message = "Сначала выбери файл"; return; }
    history_of = selected;
    show(VIEW_HISTORY);
}

static void revert_selected(void) {
    if (!selected) return;
    if (fs_revert(selected)) {
        select_entry(0);
        message = "Версия возвращена. Открой файл заново";
    } else message = "Не получилось вернуть";
}

static void open(void) {
    dir = sys_current_dir();
    view = VIEW_FOLDER;
    renaming = confirm = 0;
    message = "";
}

static void toolbar_click(int x, int y) {
    if (ui_hit(x, y, 8, 6, 70)) { go_up(); return; }
    if (view == VIEW_TRASH) {
        if (ui_hit(x, y, 84, 6, 140)) restore_selected();
        else if (ui_hit(x, y, 344, 6, 150)) empty_trash();
    } else if (view == VIEW_HISTORY) {
        if (ui_hit(x, y, 84, 6, 180)) revert_selected();
    } else {
        if (ui_hit(x, y, 84, 6, 90)) create(FS_DIR);
        else if (ui_hit(x, y, 180, 6, 80)) create(FS_FILE);
        else if (ui_hit(x, y, 266, 6, 132)) start_rename();
        else if (ui_hit(x, y, 404, 6, 90)) delete_selected();
    }
}

static void click(int x, int y, int button) {
    if (button != 1 || fs_state() != FS_OK) return;
    int n = refresh();
    if (y < LIST_Y) toolbar_click(x, y);
    else if (ui_hit(x, y, 8, FOOT, 100) && view == VIEW_FOLDER) show(VIEW_TRASH);
    else if (ui_hit(x, y, 114, FOOT, 100) && view == VIEW_FOLDER) show_history();
    else if (ui_hit(x, y, W - 104, FOOT, 46)) scroll -= VISIBLE - 1;
    else if (ui_hit(x, y, W - 54, FOOT, 46)) scroll += VISIBLE - 1;
    else if (y < LIST_Y + VISIBLE * ROW) {
        int i = scroll + (y - LIST_Y) / ROW;
        if (i >= n) select_entry(0);
        else if (list[i]->uid == selected && view == VIEW_FOLDER) open_entry(selected);  // второй щелчок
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
    else if (k == KEY_ENTER && view == VIEW_FOLDER) open_entry(selected);
    else if (k == KEY_BACKSPACE) go_up();
}

static void number(char *out, int value) {
    out[0] = (char)('0' + value / 10 % 10);
    out[1] = (char)('0' + value % 10);
}

// "02.01 09:19"
static void draw_time(int x, int y, uint32_t t, uint32_t color) {
    char text[] = "00.00 00:00";
    number(text, CLOCK_DAY(t));
    number(text + 3, CLOCK_MONTH(t));
    number(text + 6, CLOCK_HOUR(t));
    number(text + 9, CLOCK_MINUTE(t));
    gfx_text(x, y, text, color, FONT_SMALL);
}

static void draw_entry(const fs_entry_t *e, int x, int y) {
    int active = e->uid == selected;
    uint32_t color = active ? THEME_LIGHT : THEME_TEXT;
    if (active) gfx_fill(x, y, W - 20, ROW, theme->accent);
    icon_id icon = e->type == FS_DIR ? ICON_FOLDER
                 : view != VIEW_HISTORY && is_picture(e->uid) ? ICON_PICTURE : ICON_TEXT;
    gfx_icon(x + 10, y + 5, icon, 16);
    const char *name = active && renaming ? typed : e->name;
    if (view == VIEW_HISTORY) name = "Версия";
    gfx_text(x + 36, y + 4, name, color, FONT_SMALL);
    if (active && renaming) gfx_fill(x + 36 + gfx_text_width(name, FONT_SMALL), y + 5, 2, 16, color);
    draw_time(x + W - 110, y + 4, e->time, color);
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

static void draw_toolbar(int ox, int oy) {
    ui_button(ox + 8, oy + 6, 70, view == VIEW_FOLDER ? "Вверх" : "Назад", 0);
    if (view == VIEW_TRASH) {
        ui_button(ox + 84, oy + 6, 140, "Восстановить", 0);
        ui_button(ox + 344, oy + 6, 150, confirm ? "Точно?" : "Очистить корзину", confirm);
        gfx_text(ox + 10, oy + 42, "Корзина", THEME_TEXT, FONT_SMALL);
    } else if (view == VIEW_HISTORY) {
        const fs_entry_t *e = fs_get(history_of);
        ui_button(ox + 84, oy + 6, 180, "Вернуть эту версию", 0);
        gfx_text(ox + 10, oy + 42, "История файла:", THEME_TEXT, FONT_SMALL);
        if (e) gfx_text(ox + 130, oy + 42, e->name, THEME_TEXT, FONT_SMALL);
    } else {
        ui_button(ox + 84, oy + 6, 90, "+ Папка", 0);
        ui_button(ox + 180, oy + 6, 80, "+ Файл", 0);
        ui_button(ox + 266, oy + 6, 132, "Переименовать", renaming);
        ui_button(ox + 404, oy + 6, 90, "Удалить", 0);
        ui_button(ox + 8, oy + FOOT, 100, "Корзина", 0);
        ui_button(ox + 114, oy + FOOT, 100, "История", 0);
        draw_path(ox + 10, oy + 42);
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
    draw_toolbar(ox, oy);
    gfx_sunken(ox + 8, oy + LIST_Y - 2, W - 16, VISIBLE * ROW + 4, THEME_LIGHT);
    if (!n) {
        const char *empty = view == VIEW_HISTORY ? "Прошлых версий пока нет" : "Здесь пока пусто";
        gfx_text_center(ox, oy + LIST_Y + 40, W, empty, THEME_SHADOW, FONT_SMALL);
    }
    for (int i = 0; i < VISIBLE && scroll + i < n; i++)
        draw_entry(list[scroll + i], ox + 10, oy + LIST_Y + i * ROW);

    gfx_text(ox + 10, oy + FOOT + 40, message, THEME_TEXT, FONT_SMALL);
    if (n > VISIBLE) {
        ui_button(ox + W - 104, oy + FOOT, 46, "<<", 0);
        ui_button(ox + W - 54, oy + FOOT, 46, ">>", 0);
    }
}

const app_t app = {
    .title = "Проводник", .width = MIN_W, .height = MIN_H, .fill = 1,
    .open = open, .draw = draw, .click = click, .key = key,
};
