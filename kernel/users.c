// Список пользователей лежит в файле "Система/users": программам он не виден,
// потому что они видят только личную папку вошедшего.
#include "clock.h"
#include "fs.h"
#include "sha256.h"
#include "users.h"

#define ROUNDS 5000                   // замедляет подбор пароля
#define SYSTEM_DIR "Система"

typedef struct {
    char name[FIELD_SIZE];
    uint8_t salt[16], hash[32];
    uint32_t home;
    settings_t settings;
} user_t;

static struct {
    char magic[8];
    uint32_t count;
    user_t users[MAX_USERS];
} db;

static uint32_t db_file, system_dir;
static int current = -1;

static int same(const char *a, const char *b) {
    while (*a && *a == *b) a++, b++;
    return *a == *b;
}

static uint32_t find(uint32_t dir, const char *name) {
    static const fs_entry_t *list[FS_MAX_RECORDS];
    int n = fs_list(dir, list, FS_MAX_RECORDS);
    for (int i = 0; i < n; i++)
        if (same(list[i]->name, name)) return list[i]->uid;
    return 0;
}

void users_load(void) {
    current = -1;
    db.count = 0;
    system_dir = find(FS_ROOT, SYSTEM_DIR);
    db_file = system_dir ? find(system_dir, "users") : 0;
    if (!db_file || fs_read(db_file, &db, sizeof(db)) != (int)sizeof(db)
        || db.magic[0] != 'U' || db.count > MAX_USERS)
        db.count = 0;
    for (uint32_t i = 0; i < db.count; i++) db.users[i].name[FIELD_SIZE - 1] = 0;
}

static int save(void) {
    db.magic[0] = 'U';
    return db_file && fs_write(db_file, &db, sizeof(db));
}

int users_count(void) { return (int)db.count; }
const char *users_name(int user) { return db.users[user].name; }

static void make_hash(const uint8_t salt[16], const char *password, uint8_t out[32]) {
    uint8_t data[32 + 16 + FIELD_SIZE] = {0};
    for (int i = 0; i < 16; i++) data[32 + i] = salt[i];
    for (int i = 0; password[i] && i < FIELD_SIZE - 1; i++) data[48 + i] = (uint8_t)password[i];
    sha256(data, sizeof(data), out);
    for (int round = 0; round < ROUNDS; round++) {
        for (int i = 0; i < 32; i++) data[i] = out[i];
        sha256(data, sizeof(data), out);
    }
}

// соль, чтобы одинаковые пароли давали разные отпечатки
static void set_password(user_t *u, const char *password) {
    uint32_t lo, hi;
    __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi));
    struct { uint32_t lo, hi, now; uint32_t user; } seed = {lo, hi, clock_now(), (uint32_t)(u - db.users)};
    uint8_t digest[32];
    sha256(&seed, sizeof(seed), digest);
    for (int i = 0; i < 16; i++) u->salt[i] = digest[i];
    make_hash(u->salt, password, u->hash);
}

static int password_ok(const user_t *u, const char *password) {
    uint8_t hash[32], difference = 0;
    make_hash(u->salt, password, hash);
    for (int i = 0; i < 32; i++) difference |= hash[i] ^ u->hash[i];
    return !difference;
}

// первому пользователю достаются файлы, созданные до появления пользователей
static void adopt_old_files(uint32_t home) {
    static const fs_entry_t *list[FS_MAX_RECORDS];
    static uint32_t ids[FS_MAX_RECORDS];
    int n = fs_list(FS_ROOT, list, FS_MAX_RECORDS);
    for (int i = 0; i < n; i++) ids[i] = list[i]->uid;
    for (int i = 0; i < n; i++)
        if (ids[i] != home && ids[i] != system_dir) fs_move(ids[i], home);
}

int users_add(const char *name, const char *password) {
    if (db.count == MAX_USERS || !*name || same(name, SYSTEM_DIR)) return -1;
    for (uint32_t i = 0; i < db.count; i++)
        if (same(db.users[i].name, name)) return -1;

    if (!system_dir) system_dir = fs_create(FS_ROOT, SYSTEM_DIR, FS_DIR);
    if (system_dir && !db_file) db_file = fs_create(system_dir, "users", FS_FILE);
    if (!db_file) return -1;

    char folder[FS_NAME];
    fs_free_name(FS_ROOT, name, "", folder);
    uint32_t home = fs_create(FS_ROOT, folder, FS_DIR);
    if (!home) return -1;

    user_t *u = &db.users[db.count];
    *u = (user_t){.home = home};
    for (int i = 0; name[i] && i < FIELD_SIZE - 1; i++) u->name[i] = name[i];
    set_password(u, password);
    db.count++;
    if (!save()) { db.count--; return -1; }
    if (db.count == 1) adopt_old_files(home);
    return (int)db.count - 1;
}

int users_login(int user, const char *password) {
    if (user < 0 || user >= (int)db.count || !password_ok(&db.users[user], password)) return 0;
    current = user;
    return 1;
}

void users_logout(void) { current = -1; }
int users_current(void) { return current; }
uint32_t users_home(void) { return current < 0 ? FS_ROOT : db.users[current].home; }
settings_t users_settings(void) { return current < 0 ? (settings_t){0} : db.users[current].settings; }

void users_set_settings(settings_t s) {
    if (current < 0) return;
    db.users[current].settings = s;
    save();
}

int users_set_password(const char *old, const char *new) {
    if (current < 0 || !password_ok(&db.users[current], old)) return 0;
    set_password(&db.users[current], new);
    return save();
}
