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
#include "klib/time/time.h"
#include "acpi/acpi.h"
#include "drivers/keyboard/simple.h"
#include "drivers/ioapic.h"
#include "arch/x86_64/interrupts/apic/apic.h"

// Setting the base protocol revision
__attribute__((used, section(".limine_requests")))
static volatile uint64_t limine_base_revision[] = { 0xf4485f52dd2bb830, 0x5812d34d590f6e5f, 0 };

// Issue a request to initialize the graphics framebuffer.
__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST,
    .revision = 0
};

// Issue a request to get the rsdp
__attribute__((used, section(".requests")))
static volatile struct limine_rsdp_request rsdp_request = {
    .id = LIMINE_RSDP_REQUEST,
    .revision = 0
};

void draw_pixel(struct limine_framebuffer *fb, uint64_t x, uint64_t y, uint32_t color) {
    uint32_t *pixel_address = (uint32_t *)((uint8_t *)fb->address + y * fb->pitch + x * (fb->bpp / 8));
    *pixel_address = color;
}

volatile uint64_t system_ticks = 0;



void timer_tick_callback(void) {
    system_ticks++;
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
    serial_print("Kernel initialized successfully!\n");

    apic_timer_init(0x20, 1000);

    struct acpi_apic_info apic_info;

    if(rsdp_request.response != NULL && rsdp_request.response->address != NULL) {
        if(acpi_parse_madt(rsdp_request.response->address, &apic_info) == 0) {
            kprintf("I/O APIC found at phys: 0x%x, Keyboard IRQ 1 -> GSI %x\n", apic_info.ioapic_phys_addr, apic_info.irq_overrides);
        } else {
            kprintf("Failed to parse ACPI MADT\n");
        }
    }
    ioapic_init(apic_info.ioapic_phys_addr);
    uint8_t kbd_gsi = apic_info.irq_overrides[1];
    ioapic_route_irq(kbd_gsi, 0x21, apic_get_id());
    
    __asm__ volatile ("sti");
    for (;;) { __asm__("hlt"); }
}
