// Консоль: команды на русском и английском для работы с файлами и программами
#include <stddef.h>
#include "app.h"
#include "clock.h"
#include "fs.h"
#include "gfx.h"
#include "keys.h"
#include "sys.h"
#include "theme.h"
#include "utf8.h"
#include "version.h"

#define LINES 200                     // столько строк помнит экран
#define LINE 240                      // байт в строке
#define HISTORY 16
#define INPUT 160
#define STEP 18                       // высота строки
#define PAD 6

#define GREY 0xC8C8D0
#define BRIGHT 0xFFFFFF
#define ACCENT 0x9AD0FF
#define RED 0xFF8080

static char lines[LINES][LINE];
static uint32_t colors[LINES];
static int first, count;              // кольцо строк
static char input[INPUT], history[HISTORY][INPUT];
static int history_count, history_at;
static uint32_t dir = FS_ROOT;
static const fs_entry_t *list[FS_MAX_RECORDS];

// ---- строки и текст ----

static int length(const char *s) {
    int n = 0;
    while (s[n]) n++;
    return n;
}

static int same(const char *a, const char *b) {
    while (*a && *a == *b) a++, b++;
    return *a == *b;
}

// дописывает src к dst, не обрывая букву посередине
static void append(char *dst, const char *src, int size) {
    int n = length(dst);
    while (*src) {
        int k = utf8_size(*src);
        if (n + k >= size) break;
        while (k-- && *src) dst[n++] = *src++;
    }
    dst[n] = 0;
}

static void append_number(char *dst, uint32_t value, int digits, int size) {
    char text[12];
    int n = 11;
    text[n] = 0;
    do {
        text[--n] = (char)('0' + value % 10);
        value /= 10;
        digits--;
    } while (value || digits > 0);
    append(dst, text + n, size);
}

static void print_color(const char *text, uint32_t color) {
    char *line = lines[(first + count) % LINES];
    colors[(first + count) % LINES] = color;
    line[0] = 0;
    append(line, text, LINE);
    if (count < LINES) count++;
    else first = (first + 1) % LINES;
}

static void print(const char *text) { print_color(text, GREY); }
static void fail(const char *text) { print_color(text, RED); }

static int letters(const char *s) {
    int n = 0;
    for (; *s; s += utf8_size(*s)) n++;
    return n;
}

// ---- папки ----

static uint32_t find(uint32_t in, const char *name) {
    int n = fs_list(in, list, FS_MAX_RECORDS);
    for (int i = 0; i < n; i++)
        if (same(list[i]->name, name)) return list[i]->uid;
    return 0;
}

static void path(char *out, int size) {
    const fs_entry_t *chain[8];
    int depth = 0;
    for (const fs_entry_t *e = fs_get(dir); e && depth < 8; e = fs_get(e->parent)) chain[depth++] = e;
    out[0] = 0;
    if (!depth) append(out, "/", size);
    while (depth--) {
        append(out, "/", size);
        append(out, chain[depth]->name, size);
    }
}

static void prompt(char *out, int size) {
    char name[32], where[120];
    sys_user_name(name);
    path(where, sizeof(where));
    out[0] = 0;
    append(out, name, size);
    append(out, ":", size);
    append(out, where, size);
    append(out, "> ", size);
}

// отрезает от строки первое слово; имя с пробелами берётся в кавычки
static char *word(char **rest) {
    char *s = *rest;
    while (*s == ' ') s++;
    char end = ' ';
    if (*s == '"') { end = '"'; s++; }
    char *start = s;
    while (*s && *s != end) s++;
    if (*s) *s++ = 0;
    *rest = s;
    return start;
}

// всё, что осталось, - одно имя (кавычки не обязательны)
static char *tail(char *s) {
    while (*s == ' ') s++;
    int n = length(s);
    while (n && s[n - 1] == ' ') s[--n] = 0;
    if (n > 1 && s[0] == '"' && s[n - 1] == '"') { s[n - 1] = 0; s++; }
    return s;
}

// файл или папка в текущей папке; если нет - ругается
static uint32_t need(const char *name) {
    uint32_t uid = *name ? find(dir, name) : 0;
    if (!uid) fail(*name ? "Такого здесь нет" : "Напиши имя");
    return uid;
}

// ---- команды ----

static void cmd_help(char *args);

static void cmd_list(char *args) {
    (void)args;
    static const fs_entry_t *items[FS_MAX_RECORDS];
    int n = fs_list(dir, items, FS_MAX_RECORDS);
    if (!n) print("Пусто");
    for (int i = 0; i < n; i++) {
        char line[LINE] = "";
        if (items[i]->type == FS_DIR) {
            append(line, items[i]->name, LINE);
            append(line, "/", LINE);
            print_color(line, ACCENT);
        } else {
            append(line, items[i]->name, LINE);
            append(line, "   ", LINE);
            append_number(line, items[i]->size, 1, LINE);
            append(line, " байт", LINE);
            print(line);
        }
    }
}

static void go(uint32_t to) {
    dir = to;
    sys_set_dir(to);
}

static void cmd_cd(char *args) {
    const char *name = tail(args);
    if (!*name || same(name, "/")) { go(FS_ROOT); return; }
    if (same(name, "..")) {
        const fs_entry_t *here = fs_get(dir);
        go(here ? here->parent : FS_ROOT);
        return;
    }
    uint32_t uid = need(name);
    if (!uid) return;
    const fs_entry_t *e = fs_get(uid);
    if (e && e->type == FS_DIR) go(uid);
    else fail("Это не папка");
}

static void cmd_show(char *args) {
    static char data[4096];
    uint32_t uid = need(tail(args));
    if (!uid) return;
    const fs_entry_t *e = fs_get(uid);
    if (!e || e->type != FS_FILE) { fail("Это не файл"); return; }
    int n = fs_read(uid, data, sizeof(data));
    if (n < 0) { fail("Не получилось прочитать"); return; }
    if (n >= 4 && data[0] == 'I' && data[1] == 'P' && data[2] == 'I' && data[3] == 'C') {
        print("Это рисунок: открой его командой \"открыть\"");
        return;
    }
    char line[LINE];
    int at = 0;
    for (int i = 0; i < n; i++) {
        if (data[i] == '\n' || at == LINE - 1) {
            line[at] = 0;
            print(line);
            at = 0;
        }
        if (data[i] != '\n') line[at++] = data[i];
    }
    line[at] = 0;
    if (at) print(line);
}

static void make(char *args, fs_type type) {
    const char *name = tail(args);
    if (!*name) fail("Напиши имя");
    else if (find(dir, name)) fail("Такое имя уже есть");
    else if (!fs_create(dir, name, type)) fail("Не получилось создать");
}

static void cmd_mkdir(char *args) { make(args, FS_DIR); }
static void cmd_touch(char *args) { make(args, FS_FILE); }

static void cmd_delete(char *args) {
    uint32_t uid = need(tail(args));
    if (!uid) return;
    if (fs_delete(uid)) print("Убрано в корзину (вернуть: восстановить имя)");
    else fail("Не получилось удалить");
}

static void cmd_restore(char *args) {
    const char *name = tail(args);
    int n = fs_trash(list, FS_MAX_RECORDS);
    if (!*name) {
        if (!n) print("Корзина пуста");
        for (int i = 0; i < n; i++) print(list[i]->name);
        return;
    }
    for (int i = 0; i < n; i++)
        if (same(list[i]->name, name)) {
            if (fs_restore(list[i]->uid)) print("Восстановлено");
            else fail("Не получилось: может, имя уже занято");
            return;
        }
    fail("В корзине такого нет");
}

static void cmd_rename(char *args) {
    const char *from = word(&args);
    const char *to = tail(args);
    uint32_t uid = need(from);
    if (uid && (!*to || !fs_rename(uid, to))) fail("Такое имя не подходит или занято");
}

// "эхо текст" печатает, "эхо текст > файл" записывает в файл
static void cmd_echo(char *args) {
    char *to = NULL;
    for (char *s = args; *s; s++)
        if (*s == '>') { *s = 0; to = s + 1; break; }
    char *text = tail(args);
    if (!to) { print(text); return; }
    const char *name = tail(to);
    if (!*name) { fail("Напиши имя файла после >"); return; }
    uint32_t uid = find(dir, name);
    if (!uid) uid = fs_create(dir, name, FS_FILE);
    const fs_entry_t *e = fs_get(uid);
    if (!e || e->type != FS_FILE || !fs_write(uid, text, (uint32_t)length(text))) fail("Не получилось записать");
}

static const struct { const char *ru, *en; app_id app; } PROGRAMS[] = {
    {"проводник", "files", APP_FILES}, {"блокнот", "notes", APP_NOTES},
    {"paint", "рисовалка", APP_PAINT}, {"сапёр", "mines", APP_MINES},
    {"настройки", "settings", APP_SETTINGS}, {"о-системе", "about", APP_ABOUT},
};

static int run_program(const char *name) {
    for (size_t i = 0; i < sizeof(PROGRAMS) / sizeof(PROGRAMS[0]); i++)
        if (same(name, PROGRAMS[i].ru) || same(name, PROGRAMS[i].en)) {
            sys_launch(PROGRAMS[i].app, 0);
            return 1;
        }
    return 0;
}

static void cmd_open(char *args) {
    const char *name = tail(args);
    if (run_program(name)) return;
    uint32_t uid = need(name);
    if (!uid) return;
    const fs_entry_t *e = fs_get(uid);
    if (!e) return;
    if (e->type == FS_DIR) { go(uid); return; }
    char head[4];
    int picture = fs_read(uid, head, 4) == 4
        && head[0] == 'I' && head[1] == 'P' && head[2] == 'I' && head[3] == 'C';
    sys_launch(picture ? APP_PAINT : APP_NOTES, uid);
}

static void cmd_where(char *args) {
    (void)args;
    char where[LINE];
    path(where, sizeof(where));
    print(where);
}

static void cmd_who(char *args) {
    (void)args;
    char name[32];
    sys_user_name(name);
    print(name);
}

static void cmd_date(char *args) {
    (void)args;
    uint32_t t = sys_time();
    char line[64] = "";
    append_number(line, CLOCK_DAY(t), 2, sizeof(line));
    append(line, ".", sizeof(line));
    append_number(line, CLOCK_MONTH(t), 2, sizeof(line));
    append(line, "  ", sizeof(line));
    append_number(line, CLOCK_HOUR(t), 2, sizeof(line));
    append(line, ":", sizeof(line));
    append_number(line, CLOCK_MINUTE(t), 2, sizeof(line));
    print(line);
}

// визитка системы, чтобы показывать друзьям
static void cmd_about(char *args) {
    (void)args;
    char name[32], line[LINE] = "";
    sys_user_name(name);
    append(line, "   /\\       ", LINE);
    append(line, name, LINE);
    append(line, "@indigo", LINE);
    print_color(line, ACCENT);
    print_color("  /  \\  /|  Система:  " OS_NAME, ACCENT);
    print_color(" /    \\ \\|  Ядро:     своё, на C", ACCENT);
    print_color(" \\    /     Окна:     плиточные", ACCENT);
    print_color("  \\__/      Диск:     IndigoFS", ACCENT);
}

static void cmd_clear(char *args) {
    (void)args;
    first = count = 0;
}

static void cmd_exit(char *args) {
    (void)args;
    sys_exit();
}

static const struct {
    const char *en, *ru, *about;
    void (*run)(char *args);
} COMMANDS[] = {
    {"help", "помощь", "список команд", cmd_help},
    {"ls", "список", "что лежит в папке", cmd_list},
    {"cd", "перейти", "зайти в папку (.. назад)", cmd_cd},
    {"pwd", "где", "в какой я папке", cmd_where},
    {"cat", "показать", "прочитать файл", cmd_show},
    {"open", "открыть", "файл или программу", cmd_open},
    {"mkdir", "папка", "создать папку", cmd_mkdir},
    {"touch", "файл", "создать файл", cmd_touch},
    {"echo", "эхо", "напечатать; > файл записывает", cmd_echo},
    {"mv", "переименовать", "старое новое", cmd_rename},
    {"rm", "удалить", "убрать в корзину", cmd_delete},
    {"restore", "восстановить", "без имени покажет корзину", cmd_restore},
    {"whoami", "кто", "имя пользователя", cmd_who},
    {"date", "дата", "дата и время", cmd_date},
    {"fetch", "инфо", "визитка системы", cmd_about},
    {"clear", "очистить", "очистить экран", cmd_clear},
    {"exit", "выход", "закрыть консоль", cmd_exit},
};

#define COMMAND_COUNT (sizeof(COMMANDS) / sizeof(COMMANDS[0]))

static void cmd_help(char *args) {
    (void)args;
    for (size_t i = 0; i < COMMAND_COUNT; i++) {
        char line[LINE] = "";
        append(line, COMMANDS[i].en, LINE);
        append(line, " / ", LINE);
        append(line, COMMANDS[i].ru, LINE);
        while (letters(line) < 24) append(line, " ", LINE);   // по буквам, а не байтам
        append(line, COMMANDS[i].about, LINE);
        print(line);
    }
}

static void remember(const char *line) {
    if (history_count == HISTORY) {
        for (int i = 1; i < HISTORY; i++)
            for (int j = 0; j < INPUT; j++) history[i - 1][j] = history[i][j];
        history_count--;
    }
    history[history_count][0] = 0;
    append(history[history_count], line, INPUT);
    history_at = ++history_count;
}

static void run(void) {
    char shown[LINE];
    prompt(shown, LINE);
    append(shown, input, LINE);
    print_color(shown, BRIGHT);

    char copy[INPUT] = "";
    append(copy, input, INPUT);
    remember(copy);
    input[0] = 0;
    char *args = copy;
    const char *name = word(&args);
    if (!*name) return;

    for (size_t i = 0; i < COMMAND_COUNT; i++)
        if (same(name, COMMANDS[i].en) || same(name, COMMANDS[i].ru)) {
            COMMANDS[i].run(args);
            return;
        }
    if (!run_program(name)) fail("Нет такой команды. Напиши help или помощь");
}

static void recall(int step) {
    int at = history_at + step;
    if (at < 0 || at > history_count) return;
    history_at = at;
    input[0] = 0;
    if (at < history_count) append(input, history[at], INPUT);
}

static void key(int k) {
    if (k == KEY_ENTER) run();
    else if (k == KEY_BACKSPACE) utf8_chop(input);
    else if (k == KEY_UP) recall(-1);
    else if (k == KEY_DOWN) recall(1);
    else if (k >= 32 && !(k >= KEY_UP && k <= KEY_LAYOUT)) {
        char c[5] = {0};
        utf8_encode(k, c);
        append(input, c, INPUT);
    }
}

// длинная строка переносится: сколько рядов она займёт
static int rows_of(const char *s, int cols) {
    int n = letters(s);
    return n ? (n + cols - 1) / cols : 1;
}

// рисует строку по клеткам; ряды выше окна пропускаются
static void draw_line(const char *s, uint32_t color, int x, int y, int cell, int cols) {
    for (int column = 0; *s; s += utf8_size(*s), column++) {
        if (column == cols) { column = 0; y += STEP; }
        char c[5] = {0};
        for (int i = 0; i < utf8_size(*s) && s[i]; i++) c[i] = s[i];
        if (y >= 0) gfx_text(x + column * cell, y, c, color, FONT_SMALL);
    }
}

static void draw(int ox, int oy) {
    gfx_set_fonts(2);                              // в консоли всегда моноширинный шрифт
    int cell = gfx_text_width("M", FONT_SMALL);
    int cols = (gfx_width() - 2 * PAD) / cell;
    gfx_fill(ox, oy, gfx_width(), gfx_height(), 0x101018);

    char current[LINE];
    prompt(current, LINE);
    append(current, input, LINE);

    int total = rows_of(current, cols);
    for (int i = 0; i < count; i++) total += rows_of(lines[(first + i) % LINES], cols);
    int fit = (gfx_height() - 2 * PAD) / STEP;
    int y = oy + PAD - (total > fit ? total - fit : 0) * STEP;

    for (int i = 0; i < count; i++) {
        int at = (first + i) % LINES;
        draw_line(lines[at], colors[at], ox + PAD, y, cell, cols);
        y += rows_of(lines[at], cols) * STEP;
    }
    draw_line(current, BRIGHT, ox + PAD, y, cell, cols);
    int n = letters(current);
    gfx_fill(ox + PAD + n % cols * cell, y + n / cols * STEP + 2, 2, 14, ACCENT);
    gfx_set_fonts(sys_settings().font);
}

static void open(void) {
    dir = sys_current_dir();
    print_color("Консоль " OS_NAME, ACCENT);
    print("Напиши help или помощь");
}

const app_t app = {
    .title = "Консоль", .width = 400, .height = 240, .fill = 1,
    .open = open, .draw = draw, .key = key,
};
