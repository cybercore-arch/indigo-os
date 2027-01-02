// Блокнот: печатает по-русски и по-английски, открывает и сохраняет файлы
#include <stddef.h>
#include "app.h"
#include "fs.h"
#include "gfx.h"
#include "input.h"
#include "theme.h"
#include "ui.h"
#include "utf8.h"
#include "wm.h"

#define COLS 160                      // байт в строке
#define ROWS 10
#define LINE_W 400                    // ширина строки в точках
#define TEXT_Y 40
#define MAX_BYTES (ROWS * (COLS + 1))

static char text[ROWS][COLS + 1];
static int row, col;
static uint32_t file;                 // 0 - ещё не сохраняли
static int truncated;                 // файл не влез целиком: сохранять поверх нельзя
static const char *message = "";

static void clear(void) {
    for (int y = 0; y < ROWS; y++)
        for (int x = 0; x <= COLS; x++) text[y][x] = 0;
    row = col = truncated = 0;
    file = 0;
    message = "";
}

static int line_end(void) {
    int n = 0;
    while (text[row][n]) n++;
    return n;
}

// буквы разной ширины, поэтому проверяем не только число байт
static int fits(const char *c, int size) {
    return col + size <= COLS
        && gfx_text_width(text[row], FONT_SMALL) + gfx_text_width(c, FONT_SMALL) <= LINE_W;
}

static int new_line(void) {
    if (row == ROWS - 1) return 0;
    row++;
    col = line_end();
    return 1;
}

// c - один символ в UTF-8
static int put(const char *c) {
    int size = utf8_size(c[0]);
    if (!fits(c, size) && !new_line()) return 0;
    if (!fits(c, size)) return 0;
    for (int i = 0; i < size; i++) text[row][col++] = c[i];
    text[row][col] = 0;
    return 1;
}

void notes_open_file(uint32_t uid) {
    static char data[MAX_BYTES + 1];
    wm_open(WIN_NOTES);
    clear();
    const fs_entry_t *e = fs_get(uid);
    int n = fs_read(uid, data, MAX_BYTES);
    if (!e || n < 0) { message = "Не получилось открыть"; return; }
    file = uid;
    truncated = e->size > (uint32_t)n;
    for (int i = 0, size; i < n; i += size) {
        char c[4] = {0};
        size = utf8_size(data[i]);
        for (int j = 0; j < size && i + j < n; j++) c[j] = data[i + j];
        if (data[i] == '\n' ? !new_line() : !put(c)) { truncated = 1; break; }
    }
    if (truncated) message = "Файл слишком большой, показано начало";
}

static void save(void) {
    static char data[MAX_BYTES];
    uint32_t n = 0;
    int last = ROWS - 1;
    while (last > 0 && !text[last][0]) last--;
    for (int y = 0; y <= last; y++) {
        for (int x = 0; text[y][x]; x++) data[n++] = text[y][x];
        if (y < last) data[n++] = '\n';
    }
    if (fs_state() != FS_OK) { message = "Нет диска, сохранить некуда"; return; }
    if (truncated) { message = "Не сохраняю: файл открыт не целиком"; return; }
    if (!fs_get(file)) {
        char name[FS_NAME];
        uint32_t dir = files_current_dir();
        fs_free_name(dir, "Заметка", ".txt", name);
        file = fs_create(dir, name, FS_FILE);
    }
    message = file && fs_write(file, data, n) ? "Сохранено" : "Не получилось сохранить";
}

static void key(int k) {
    message = "";
    if (k == KEY_BACKSPACE) {
        if (col) col = utf8_chop(text[row]);
        else if (row) { row--; col = line_end(); }
    } else if (k == KEY_ENTER) {
        new_line();
    } else if (k >= 32 && k != KEY_UP && k != KEY_DOWN && k != KEY_WIN) {
        char c[4];
        utf8_encode(k, c);
        put(c);
    }
}

static void click(int x, int y, int button) {
    if (button != 1) return;
    if (ui_hit(x, y, 4, 6, 80)) clear();
    else if (ui_hit(x, y, 90, 6, 110)) save();
}

static void draw(int ox, int oy) {
    ui_button(ox + 4, oy + 6, 80, "Новый", 0);
    ui_button(ox + 90, oy + 6, 110, "Сохранить", 0);
    const fs_entry_t *e = fs_get(file);
    gfx_text(ox + 212, oy + 11, e ? e->name : "Без названия", THEME_SHADOW, FONT_SMALL);

    gfx_fill(ox + 4, oy + TEXT_Y, LINE_W + 16, ROWS * 18 + 8, THEME_LIGHT);
    for (int i = 0; i < ROWS; i++)
        gfx_text(ox + 12, oy + TEXT_Y + 4 + i * 18, text[i], THEME_TEXT, FONT_SMALL);
    gfx_fill(ox + 12 + gfx_text_width(text[row], FONT_SMALL), oy + TEXT_Y + 4 + row * 18, 2, 16, THEME_ACCENT);
    gfx_text(ox + 8, oy + TEXT_Y + ROWS * 18 + 12, message, THEME_TEXT, FONT_SMALL);
}

const app_t app_notes = {
    .title = "Блокнот", .width = LINE_W + 24, .height = TEXT_Y + ROWS * 18 + 34,
    .start_x = 220, .start_y = 180,
    .draw = draw, .click = click, .key = key,
};
