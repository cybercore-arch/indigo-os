// IndigoFS: своя файловая система с папками и "машиной времени":
// удалённое лежит в корзине, прошлые версии файлов хранятся, пока на диске есть место.
// Файлы, папки и версии называются по номеру (uid), который никогда не повторяется.
#pragma once
#include <stdint.h>

#define FS_ROOT 0
#define FS_NAME 47                    // байт на имя вместе с нулём в конце
#define FS_MAX_RECORDS 1024           // файлы, папки и версии вместе

typedef enum { FS_OK, FS_NO_DISK, FS_FOREIGN, FS_ERROR } fs_status;
typedef enum { FS_FILE = 1, FS_DIR = 2, FS_VERSION = 3 } fs_type;

typedef struct {
    uint32_t uid;
    uint32_t parent;                  // папка; у версии - номер файла
    uint32_t first, size;
    uint32_t order;                   // чем меньше, тем старее: такое уходит первым
    uint32_t time;                    // когда изменили или удалили (см. clock.h)
    uint8_t type;                     // 0 - запись свободна
    uint8_t deleted;                  // лежит в корзине
    char name[FS_NAME];
    uint8_t unused[55];
} fs_entry_t;                         // 128 байт, так же лежит на диске

fs_status fs_mount(void);             // пустой диск размечает, чужой не трогает
fs_status fs_state(void);

const fs_entry_t *fs_get(uint32_t uid);                          // NULL, если нет или в корзине
int fs_list(uint32_t dir, const fs_entry_t **out, int max);      // сначала папки, по алфавиту
uint32_t fs_create(uint32_t dir, const char *name, fs_type type);   // uid или 0
int fs_rename(uint32_t uid, const char *name);
int fs_delete(uint32_t uid);                                     // в корзину
int fs_write(uint32_t uid, const void *data, uint32_t size);     // старое станет версией
int fs_read(uint32_t uid, void *buf, uint32_t max);              // сколько байт или -1
// "Имя.txt", а если занято - "Имя 2.txt" и так далее
void fs_free_name(uint32_t dir, const char *stem, const char *ext, char out[FS_NAME]);

// машина времени; списки идут от нового к старому
int fs_trash(const fs_entry_t **out, int max);
int fs_restore(uint32_t uid);
int fs_empty_trash(void);
int fs_versions(uint32_t file, const fs_entry_t **out, int max);
int fs_revert(uint32_t version);      // вернуть версию; то, что было, тоже сохранится

// это нужно только ядру, чтобы разделять пользователей
int fs_within(uint32_t uid, uint32_t dir);          // лежит ли внутри папки (и корзина, и версии)
int fs_move(uint32_t uid, uint32_t dir);
int fs_restore_to(uint32_t uid, uint32_t fallback);  // если прежней папки нет - в fallback
int fs_empty_trash_in(uint32_t dir);
