#include "simple.h"
#include "lib/stdio.h"
#include <stdint.h>

extern uint8_t inb(uint16_t port);

void keyboard_irq_callback(void) {
    uint8_t scancode = inb(0x60);
    kprintf("Key scancode: %x\n", scancode);
}