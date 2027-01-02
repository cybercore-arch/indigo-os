#include <stddef.h>
#include "log.h"
#include "pmm.h"
#include "proc.h"
#include "programs.h"
#include "vmm.h"
#include "wm.h"

#define DESKTOP APP_COUNT             // номера служебных задач
#define IDLE (APP_COUNT + 1)
#define TASKS (APP_COUNT + 2)
#define KSTACK 16384
#define USER_STACK_TOP 0x7FFFF000ull
#define USER_STACK_PAGES 16

static proc_t tasks[TASKS];
static uint8_t stacks[TASKS][KSTACK] __attribute__((aligned(16)));
static int current = DESKTOP, last_app, active, redraw;

static void idle(void) {
    for (;;) __asm__ volatile("sti; hlt");
}

static frame_t *first_frame(int task) {
    frame_t *f = (frame_t *)(stacks[task] + KSTACK) - 1;
    *f = (frame_t){.rflags = 0x202};
    return f;
}

void proc_init(void) {
    frame_t *f = first_frame(IDLE);
    f->rip = (uint64_t)idle;
    f->cs = SEL_KCODE;
    f->ss = SEL_KDATA;
    f->rsp = (uint64_t)(stacks[IDLE] + KSTACK / 2);
    tasks[IDLE] = (proc_t){.running = 1, .frame = f};
    tasks[DESKTOP].running = 1;
    active = 1;
    proc_changed();                   // нарисовать стол в первый раз
}

proc_t *proc_get(app_id id) { return &tasks[id]; }
proc_t *proc_current(void) { return &tasks[current]; }
app_id proc_current_id(void) { return (app_id)current; }

// раскладывает программу (ELF) в её память; возвращает точку входа или 0
static uint64_t load(uint64_t *space, const uint8_t *file) {
    const struct {
        uint8_t ident[16]; uint16_t type, machine; uint32_t version;
        uint64_t entry, phoff, shoff; uint32_t flags; uint16_t ehsize, phentsize, phnum;
    } *head = (const void *)file;
    const struct {
        uint32_t type, flags; uint64_t offset, vaddr, paddr, filesz, memsz, align;
    } *part = (const void *)(file + head->phoff);

    for (int i = 0; i < head->phnum; i++) {
        if (part[i].type != 1) continue;               // только загружаемые куски
        for (uint64_t done = 0; done < part[i].memsz;) {
            uint64_t address = part[i].vaddr + done, in_page = address % PAGE;
            uint8_t *page = vmm_map(space, address - in_page);
            if (!page) return 0;
            for (; in_page < PAGE && done < part[i].memsz; in_page++, done++)
                page[in_page] = done < part[i].filesz ? file[part[i].offset + done] : 0;
        }
    }
    return head->entry;
}

int proc_start(app_id id) {
    proc_t *p = &tasks[id];
    if (p->running) return 1;
    uint64_t *space = vmm_create();
    if (!space) return 0;
    uint64_t entry = load(space, PROGRAMS[id]);
    int ok = entry != 0;
    for (int i = 1; ok && i <= USER_STACK_PAGES; i++)
        ok = vmm_map(space, USER_STACK_TOP - i * PAGE) != NULL;
    if (!ok) { vmm_destroy(space); log_text("не хватило памяти\n"); return 0; }

    frame_t *f = first_frame(id);
    f->rip = entry;
    f->cs = SEL_UCODE;
    f->ss = SEL_UDATA;
    f->rsp = USER_STACK_TOP - 8;
    *p = (proc_t){.running = 1, .space = space, .frame = f};
    return 1;
}

static size_t surface_pages(const proc_t *p) {
    return ((size_t)p->width * p->height * 4 + PAGE - 1) / PAGE;
}

void proc_kill(app_id id) {
    proc_t *p = &tasks[id];
    if (!p->running) return;
    wm_remove(id);
    if (p->surface) pmm_free(p->surface, surface_pages(p));
    if (current == (int)id) vmm_switch(NULL);          // нельзя стереть память под собой
    vmm_destroy(p->space);
    *p = (proc_t){0};
    proc_changed();
}

void proc_send(app_id id, app_event_t event) {
    proc_t *p = &tasks[id];
    if (!p->running || p->head - p->tail == QUEUE_SIZE) return;
    p->queue[p->head++ % QUEUE_SIZE] = event;
    p->blocked = 0;
}

void proc_wake_desktop(void) { tasks[DESKTOP].blocked = 0; }

void proc_changed(void) {
    redraw = 1;
    proc_wake_desktop();
}

int proc_take_redraw(void) {
    int r = redraw;
    redraw = 0;
    return r;
}

void proc_sleep_desktop(void) {
    tasks[DESKTOP].blocked = 1;
    __asm__ volatile("int $0x81");                     // отдать процессор
}

static int ready(int task) { return tasks[task].running && !tasks[task].blocked; }

// рабочий стол важнее всех, чтобы мышь не тормозила; программы - по очереди
static int choose(void) {
    if (ready(DESKTOP)) return DESKTOP;
    for (int i = 1; i <= APP_COUNT; i++) {
        int task = (last_app + i) % APP_COUNT;
        if (ready(task)) return last_app = task;
    }
    return IDLE;
}

frame_t *proc_schedule(frame_t *frame) {
    if (!active) return frame;
    if (tasks[current].running) tasks[current].frame = frame;
    current = choose();
    vmm_switch(tasks[current].space);
    interrupts_set_stack((uint64_t)(stacks[current] + KSTACK));
    return tasks[current].frame;
}
