// Точка входа ядра Indigo OS
#include <stddef.h>
#include <limine.h>
#include "fs.h"
#include "gfx.h"
#include "users.h"
#include "interrupts.h"
#include "log.h"
#include "pmm.h"
#include "proc.h"
#include "screen.h"
#include "vmm.h"
#include "screens.h"
#include "timer.h"

// Просим у загрузчика Limine видеопамять
__attribute__((used, section(".requests_start_marker")))
static volatile LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".requests")))
static volatile LIMINE_BASE_REVISION(3);

__attribute__((used, section(".requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST,
    .revision = 0
};

__attribute__((used, section(".requests")))
static volatile struct limine_memmap_request memmap_request = {
    .id = LIMINE_MEMMAP_REQUEST,
    .revision = 0
};

__attribute__((used, section(".requests")))
static volatile struct limine_hhdm_request hhdm_request = {
    .id = LIMINE_HHDM_REQUEST,
    .revision = 0
};

__attribute__((used, section(".requests_end_marker")))
static volatile LIMINE_REQUESTS_END_MARKER;

static void halt(void) {
    for (;;) __asm__ volatile("cli; hlt");
}

void kmain(void) {
    if (!LIMINE_BASE_REVISION_SUPPORTED) halt();
    if (!framebuffer_request.response || framebuffer_request.response->framebuffer_count < 1) halt();

    struct limine_framebuffer *fb = framebuffer_request.response->framebuffers[0];
    if (fb->bpp != 32) halt();
    screen_init(fb->address, (int)fb->width, (int)fb->height, (int)fb->pitch);

    log_init();
    if (!memmap_request.response || !hhdm_request.response) halt();
    pmm_init(memmap_request.response, hhdm_request.response->offset);
    vmm_init();
    interrupts_init();
    timer_init();
    irq_enable();
    for (int percent = 0; percent <= 100; percent += 5) {
        boot_screen_draw(percent);
        screen_present();
        timer_wait_ms(120);
    }
    fs_mount();
    users_load();
    irq_disable();
    input_init();
    proc_init();
    desktop_init();
    irq_enable();

    // дальше этот код - задача "рабочий стол"
    for (;;) {
        irq_disable();
        int redraw = proc_take_redraw() | desktop_tick();
        event_t e;
        // сначала разбираем всё накопившееся, потом рисуем один раз
        for (int i = 0; i < 64 && (e = input_poll()).type != EVENT_NONE; i++)
            redraw |= desktop_handle(&e);
        if (redraw) {
            desktop_draw();
            irq_enable();
            screen_present();
        } else {
            if (!input_pending()) proc_sleep_desktop();
            irq_enable();
        }
    }
}
