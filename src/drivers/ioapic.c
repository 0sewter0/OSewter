#include "ioapic.h"

extern void vmm_map(uint64_t* pml4_virt, uint64_t virt, uint64_t phys, uint64_t flags);
extern uint64_t get_pml4_address(void);

#define VMM_WRITE_THROUGH (1 << 3)
#define VMM_CACHE_DISABLE (1 << 4)
#define VMM_WRITABLE (1ULL << 1)

static uintptr_t g_ioapic_base = 0;

static uint32_t ioapic_read(uint8_t reg) {
    *(volatile uint32_t*)(g_ioapic_base + IOAPIC_REGSEL) = reg;
    return *(volatile uint32_t*)(g_ioapic_base + IOAPIC_IOWIN);
}

static void ioapic_write(uint8_t reg, uint32_t value) {
    *(volatile uint32_t*)(g_ioapic_base + IOAPIC_REGSEL) = reg;
    *(volatile uint32_t*)(g_ioapic_base + IOAPIC_IOWIN) = value;
}

void ioapic_init(uint64_t phys_addr) {
    g_ioapic_base = 0xffffffff90001000; // Virtual address

    uint64_t flags = VMM_WRITABLE | VMM_CACHE_DISABLE | VMM_WRITE_THROUGH;
    vmm_map((uint64_t*)get_pml4_address(), g_ioapic_base, phys_addr, flags);

    uint32_t ver = ioapic_read(IOAPIC_REG_VER);
    uint8_t max_entries = ((ver >> 16) & 0xFF) + 1;

    // Mask all I/O APIC inputs at startup to avoid picking up random noise
    for(uint8_t i = 0; i < max_entries; i++) {
        ioapic_write(IOAPIC_REDTBL_BASE + (i * 2), IOAPIC_MASKED);
        ioapic_write(IOAPIC_REDTBL_BASE + (i * 2) + 1, 0);
    }
}

void ioapic_route_irq(uint8_t gsi, uint8_t vector, uint32_t apic_id) {
    uint32_t reg_low  = IOAPIC_REDTBL_BASE + (gsi * 2);
    uint32_t reg_high = reg_low + 1;

    // Higher 32 bits: bits 24–31 specify the APIC ID of the processor that will receive the interrupt 
    ioapic_write(reg_high, (apic_id & 0xFF) << 24);

    // Lower 32 bits: interrupt vector (bits 0-7), mode Fixed (0), Edge-triggered (0), Active High (0), Unmasked (0)
    ioapic_write(reg_low, vector);
}