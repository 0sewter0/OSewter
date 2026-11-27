#include "time.h"

extern volatile uint64_t system_ticks;

uint64_t get_uptime_ms(void) {
    return system_ticks;
}

void sleep_ms(uint64_t ms) {
    uint64_t target_ticks = system_ticks + ms;

    while(system_ticks < target_ticks) {
        // Stop the kernel until the next interrupt
        __asm__ volatile ("hlt");
    }
}