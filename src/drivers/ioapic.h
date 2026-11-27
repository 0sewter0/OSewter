#pragma once

#include <stdint.h>

// I/O APIC MMIO window offsets
#define IOAPIC_REGSEL               0x00
#define IOAPIC_IOWIN                0x10

// Internal I/O APIC registers 
#define IOAPIC_REG_ID               0x00
#define IOAPIC_REG_VER              0x01
#define IOAPIC_REG_ARB              0x02
#define IOAPIC_REDTBL_BASE          0x10

// Flags for Redirection Entry
#define IOAPIC_MASKED               (1 << 16)

void ioapic_init(uint64_t phys_addr);

/* Configures a Global System Interrupt (GSI) route to a specific processor vector.
gsi The pin number on the I/O APIC (e.g., from irq_overrides[1] for a keyboard).
vector The interrupt vector in the IDT (e.g., 0x21).
apic_id The ID of the target processor (obtained via apic_get_id()).
 */
void ioapic_route_irq(uint8_t gsi, uint8_t vector, uint32_t apic_id);
