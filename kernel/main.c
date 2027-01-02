// Точка входа ядра Indigo OS
#include <stddef.h>
#include <limine.h>
#include "fs.h"
#include "gfx.h"
#include "interrupts.h"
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
    gfx_init(fb->address, (int)fb->width, (int)fb->height, (int)fb->pitch);

    interrupts_init();
    timer_init();
    irq_enable();
    for (int percent = 0; percent <= 100; percent += 5) {
        boot_screen_draw(percent);
        gfx_present();
        timer_wait_ms(120);
    }
    fs_mount();
    irq_disable();
    input_init();
    irq_enable();
    desktop_init();
    desktop_draw();
    gfx_present();

    for (;;) {
        int redraw = 0;
        event_t e;
        // сначала разбираем всё накопившееся, потом рисуем один раз
        for (int i = 0; i < 64 && (e = input_poll()).type != EVENT_NONE; i++)
            redraw |= desktop_handle(&e);
        if (redraw) {
            desktop_draw();
            gfx_present();
        }
        // делать нечего: процессор спит до следующего прерывания
        irq_disable();
        if (input_pending()) irq_enable();
        else irq_wait();
    }
}
