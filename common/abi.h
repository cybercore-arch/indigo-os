// Договор между ядром и программами: номера программ, системных вызовов и события
#pragma once
#include <stdint.h>

typedef enum { APP_MINES, APP_PAINT, APP_NOTES, APP_ABOUT, APP_FILES, APP_SETTINGS, APP_TERMINAL,
               APP_COUNT } app_id;

// int 0x80: номер в rax, аргументы в rdi, rsi, rdx, rcx, r8; ответ в rax
enum {
    SYS_EXIT, SYS_WINDOW, SYS_PRESENT, SYS_EVENT, SYS_LAUNCH, SYS_GET_DIR, SYS_SET_DIR, SYS_PANIC,
    SYS_FS_STATE, SYS_FS_GET, SYS_FS_LIST, SYS_FS_CREATE, SYS_FS_RENAME, SYS_FS_DELETE,
    SYS_FS_WRITE, SYS_FS_READ, SYS_FS_FREE_NAME, SYS_FS_TRASH, SYS_FS_RESTORE,
    SYS_FS_EMPTY_TRASH, SYS_FS_VERSIONS, SYS_FS_REVERT,
    SYS_SETTINGS, SYS_SET_SETTINGS, SYS_ADD_USER, SYS_SET_PASSWORD,
    SYS_USER_NAME, SYS_TIME
};

#define WINDOW_MAX_W 1024              // больше окно не бывает
#define WINDOW_MAX_H 768
#define TITLE_BYTES 32

typedef enum { APP_NONE, APP_CLICK, APP_DRAG, APP_KEY, APP_OPEN, APP_SETTINGS_CHANGED, APP_RESIZE } app_event_type;

typedef struct {
    int type;                  // app_event_type
    int x, y, button;          // мышь: точка внутри окна; APP_RESIZE: размер
    int key;
    uint32_t file;             // для APP_OPEN
} app_event_t;
