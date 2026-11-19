#include <stdint.h>
#include <stddef.h>

#include "limine.h"
#include "arch/x86_64/gdt/gdt.h"
#include "arch/x86_64/idt/idt.h"
#include "mm/pmm.h"
#include "mm/vmm.h"
#include "arch/x86_64/gdt/tss/tss.h"
#include "drivers/serial.h"
#include "lib/stdio.h"
#include "arch/x86_64/interrupts/apic/apic.h"

// Setting the base protocol revision
__attribute__((used, section(".limine_requests")))
static volatile uint64_t limine_base_revision[] = { 0xf4485f52dd2bb830, 0x5812d34d590f6e5f, 0 };

// We issue a request to initialize the graphics framebuffer.
__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST,
    .revision = 0
};

void draw_pixel(struct limine_framebuffer *fb, uint64_t x, uint64_t y, uint32_t color) {
    uint32_t *pixel_address = (uint32_t *)((uint8_t *)fb->address + y * fb->pitch + x * (fb->bpp / 8));
    *pixel_address = color;
}

volatile uint64_t system_ticks = 0;

void timer_tick_callback(void) {
    system_ticks++;
    if(system_ticks % 1000 == 0) {
        kprintf("1 second passed. Total ticks: %x\n", system_ticks);
    }
}

// Long mode
void _start(void) {
    if(framebuffer_request.response == NULL || framebuffer_request.response->framebuffer_count < 1) {
        for (;;) { __asm__("hlt"); }
    }

    gdt_init();
    idt_init();
    pmm_init();
    vmm_init();
    init_tss();
    apic_init();
    serial_init();
    serial_print("Serial logging driver initialized inside the terminal\n");
    serial_print("Kernel initialized successfully!");

    apic_timer_init(0x20, 1000);

    __asm__ volatile ("sti");

    for (;;) { __asm__("hlt"); }
}
