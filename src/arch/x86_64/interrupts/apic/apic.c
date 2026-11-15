#include "apic.h"
#include "arch/x86_64/interrupts/pic/pic.h"
#include "mm/vmm.h"

uint64_t rdmsr(uint32_t msr) {
    uint32_t low, high;
    __asm__ volatile("rdmsr" : "=a"(low), "=d"(high) : "c"(msr));
    return ((uint64_t)high << 32) | low;
}

void wrmsr(uint32_t msr, uint64_t value) {
    uint32_t low = value & 0xFFFFFFFF;
    uint32_t high = value >> 32;
    __asm__ volatile("wrmsr" :: "a"(low), "d"(high), "c"(msr) : "memory");
}

extern uint64_t get_pml4_address(void);

uintptr_t g_lapic_base = 0;

static inline uint32_t lapic_read(uint32_t reg) {
    return *(volatile uint32_t*)(g_lapic_base + reg);
}

static inline void lapic_write(uint32_t reg, uint32_t value) {
    *(volatile uint32_t*)(g_lapic_base + reg) = value;
}

extern void outb(uint16_t port, uint8_t value);

void apic_init(void) {
    turn_off_pic();
    uint64_t apic_base_msr = rdmsr(IA32_APIC_BASE_MSR);
    uintptr_t lapic_phys_base = apic_base_msr & IA32_APIC_BASE_MSR_BASE_MASK;

    if(lapic_phys_base == 0) {
        lapic_phys_base = 0xFEE00000;
    }

    g_lapic_base = 0xffffffff90000000; 

    // Rewrite the APIC page with cache-disable flags (PCD + PWT) set.
    uint64_t apic_page_flags = VMM_WRITABLE | VMM_CACHE_DISABLE | VMM_WRITE_THROUGH;
    vmm_map((uint64_t*)get_pml4_address(), g_lapic_base, lapic_phys_base, apic_page_flags);

    // Turning on
    apic_base_msr |= IA32_APIC_BASE_MSR_ENABLE;
    wrmsr(IA32_APIC_BASE_MSR, apic_base_msr);

    // Spurious vector 0xFF
    lapic_write(LAPIC_REG_SPURIOUS, lapic_read(LAPIC_REG_SPURIOUS) | LAPIC_SPURIOUS_ENABLE | 0xFF);

    // Error vector on 0xFE
    lapic_write(LAPIC_REG_LVT_ERROR, 0xFE);

    // Mask LINT0 and LINT1
    lapic_write(LAPIC_REG_LVT_LINT0, LAPIC_LVT_MASKED);
    lapic_write(LAPIC_REG_LVT_LINT1, LAPIC_LVT_MASKED);

    // Allow interrupts
    lapic_write(LAPIC_REG_TPR, 0);

    apic_eoi();
}


uint32_t apic_get_id(void) {
    // In xAPIC ID is located in the 24-31 bits of ID register
    return lapic_read(LAPIC_REG_ID) >> 24;
}

void apic_eoi() {
    *(volatile uint32_t*)(g_lapic_base + LAPIC_REG_EOI) = 0;
}
