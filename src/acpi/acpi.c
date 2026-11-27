#include <stddef.h>
#include "acpi.h"
#include "stdbool.h"

extern void* phys_to_virt(uint64_t phys_addr);

static bool signature_match(const char* sig1, const char* sig2) {
    for(int i = 0; i < 4; i++) {
        if(sig1[i] != sig2[i]) return false;
    }
    return true;
}

int acpi_parse_madt(void* rsdp_virt, struct acpi_apic_info* out_info) {
    if(!rsdp_virt || !out_info) return -1;

    // By default, assume that ISA IRQs 0–15 map one-to-one to GSI pins 0–15.
    for(int i = 0; i < 16; i++) {
        out_info->irq_overrides[i] = i;
    }
    out_info->ioapic_phys_addr = 0;

    struct acpi_rsdp* rsdp = (struct acpi_rsdp*)rsdp_virt;
    struct acpi_madt* madt = NULL;

    // if >= 2 -> XSDT. Use 64 bit pointers
    if(rsdp->revision >= 2 && rsdp->xsdt_address != 0) {
        struct sdt_header* xsdt = (struct sdt_header*)phys_to_virt(rsdp->xsdt_address);
        size_t entries_count = (xsdt->length - sizeof(struct sdt_header)) / sizeof(uint64_t);
        uint64_t* pointers = (uint64_t*)((uintptr_t)xsdt + sizeof(struct sdt_header));

        for(size_t i = 0; i < entries_count; i++) {
            struct sdt_header* header = (struct sdt_header*)phys_to_virt(pointers[i]);
            if(signature_match(header->signature, "APIC")) {
                madt = (struct acpi_madt*)header;
                break;
            }
        }
    } else {
        // (ACPI 1.0)
        struct sdt_header* rsdt = (struct sdt_header*)phys_to_virt(rsdp->rsdt_address);
        size_t entries_count = (rsdt->length - sizeof(struct sdt_header)) / sizeof(uint32_t);
        uint32_t* pointers = (uint32_t*)((uintptr_t)rsdt + sizeof(struct sdt_header));

        for(size_t i = 0; i < entries_count; i++) {
            struct sdt_header* header = (struct sdt_header*)phys_to_virt(pointers[i]);
            if(signature_match(header->signature, "APIC")) {
                madt = (struct acpi_madt*)header;
                break;
            }
        }
    }

    if (!madt) return -1; // MADT not found

    // Iterate through all variable length records within the MADT
    uintptr_t current = (uintptr_t)madt + sizeof(struct acpi_madt);
    uintptr_t end     = (uintptr_t)madt + madt->header.length;

    while(current < end) {
        struct madt_entry_header* entry = (struct madt_entry_header*)current;

        if(entry->length < sizeof(struct madt_entry_header)) {
            break;
        }

        if(entry->type == 1) {
            // Type 1: I/O APIC found
            struct madt_ioapic* ioapic = (struct madt_ioapic*)current;
            // Take the first I/O APIC, which handles the lower-range interrupts (gsi_base == 0).
            if (ioapic->gsi_base == 0) {
                out_info->ioapic_phys_addr = ioapic->ioapic_address;
                out_info->ioapic_gsi_base  = ioapic->gsi_base;
            }
        } else if(entry->type == 2) {
            // Type 2: Interrupt redefinition (Interrupt Source Override)
            struct madt_iso* iso = (struct madt_iso*)current;
            if (iso->irq_source < 16) {
                out_info->irq_overrides[iso->irq_source] = iso->gsi;
            }
        }

        current += entry->length;
        
    }

    return (out_info->ioapic_phys_addr != 0) ? 0 : -1;
}
