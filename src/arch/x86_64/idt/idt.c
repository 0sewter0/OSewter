#include "idt.h"
#include "lib/stdio.h"

extern void* isr_stub_table[];

// A table of 256 interrupt descriptors
static struct idt_entry idt[256];
static struct idt_pointer idt_ptr;

// Internal function for registering an interrupt handler
void idt_set_descriptor(uint8_t vector, void* isr, uint8_t attributes, uint8_t ist) {
    uint64_t addr = (uint64_t)isr;

    idt[vector].isr_low    = (uint16_t)(addr & 0xFFFF);
    idt[vector].kernel_cs  = 0x08; // kernel code segment
    idt[vector].ist        = (ist & 0x7);
    idt[vector].attributes = attributes;
    idt[vector].isr_mid    = (uint16_t)((addr >> 16) & 0xFFFF);
    idt[vector].isr_high   = (uint32_t)((addr >> 32) & 0xFFFFFFFF);
    idt[vector].reserved   = 0;
}

extern void apic_error_handler(void);
extern void apic_spurious_handler(void);
extern void apic_timer_handler(void);
extern void keyboard_handler(void);

void idt_init(void) {
    idt_ptr.limit = (sizeof(struct idt_entry) * 256) - 1;
    idt_ptr.base  = (uint64_t)&idt;

    // The attribute flag 0x8E means:
    // Bit 7 (Present) = 1 (Valid descriptor)
    // Bits 6-5 (DPL)  = 00 (Ring 0)
    // Bit 4 (Storage) = 0 (For interrupt gates)
    // Bits 3-0 (Type) = 1110 (0xE - 64-bit Interrupt Gate)

    for(uint8_t vector = 0; vector < 32; vector++) {
        idt_set_descriptor(vector, isr_stub_table[vector], 0x8E, 0);
    }    
    idt_set_descriptor(8, isr_stub_table[8], 0x8E, 1);

    idt_set_descriptor(0xFE, (void*)apic_error_handler, 0x8E, 0);
    idt_set_descriptor(0xFF, (void*)apic_spurious_handler, 0x8E, 0);
    idt_set_descriptor(0x20, (void*)apic_timer_handler, 0x8E, 0);
    idt_set_descriptor(0x21, (void*)keyboard_handler, 0x8E, 0);

    __asm__ volatile ("lidt %0" :: "m"(idt_ptr));
}

static const char* exception_messages[] = {
    "Division By Zero", "Debug", "Non Maskable Interrupt", "Breakpoint",
    "Into Detected Overflow", "Out of Bounds", "Invalid Opcode", "No Coprocessor",
    "Double Fault", "Coprocessor Segment Overrun", "Bad TSS", "Segment Not Present",
    "Stack Fault", "General Protection Fault", "Page Fault", "Unknown Interrupt",
    "Fault", "Machine Check", "SIMD Floating-Point", "Virtualization",
    "Control Protection", "Reserved", "Reserved", "Reserved",
    "Reserved", "Reserved", "Reserved", "Reserved",
    "Reserved", "Reserved", "Hypervisor Injection", "VMM Communication"
};

void idt_handler(struct interrupt_frame* frame) {
    if(frame->interrupt_number < 32) {
        kprintf("\n  KERNEL PANIC: Unhandled Processor Exception\n");

        kprintf("Exception: ");
        if(frame->interrupt_number < 16) {
            kprintf(exception_messages[frame->interrupt_number]);
        } else {
            kprintf("Reserved/Unknown Fault");
        }
        kprintf("\n");
        // if Page Fault (14), reading the register CR2.
        // It is in CR2 that the processor records the exact memory address that the program has touched
        if(frame->interrupt_number == 14) {
            uint64_t faulty_address;
            __asm__ volatile ("mov %%cr2, %0" : "=r"(faulty_address));

            kprintf("CR2 (Faulty Memory Address): %x", faulty_address, "\n");
            kprintf("Error code: %x", frame->error_code);
        }
        kprintf("Crash location (RIP): %x", frame->rip, "\n");
        for (;;) { __asm__("hlt"); }
    }
}