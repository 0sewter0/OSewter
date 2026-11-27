#pragma once
#include <stdint.h>

struct acpi_rsdp {
    char     signature[8];
    uint8_t  checksum;
    char     oem_id[6];
    uint8_t  revision;          // 0 = ACPI 1.0, 2 = ACPI 2.0+
    uint32_t rsdt_address;      // 32 bit physical address of the RSDT

    // Access granted if only revision >= 2
    uint32_t length;
    uint64_t xsdt_address;      // 64 bit physical address of the XSDT
    uint8_t  extended_checksum;
    uint8_t  reserved[3];
} __attribute__((packed));


struct sdt_header {
    char signature[4];
    uint32_t length;
    uint8_t revision;
    uint8_t checksum;
    char OEMID[6];
    char OEMTableID[8];
    uint32_t OEMRevision;
    uint32_t creatorID;
    uint32_t creatorRevision;
} __attribute__ ((packed));

struct acpi_madt {
    struct sdt_header header;
    uint32_t local_apic_address;
    uint32_t flags;
    // struct madt_entry_header
} __attribute__((packed));

struct madt_entry_header {
    uint8_t type;
    uint8_t length;
} __attribute__((packed));

// MADT Type 1: I/O APIC 
struct madt_ioapic {
    struct madt_entry_header header;
    uint8_t  ioapic_id;
    uint8_t  reserved;
    uint32_t ioapic_address;    // Physical address of the I/O APIC
    uint32_t gsi_base;          // Global System Interrupt (GSI) base number
} __attribute__((packed));

// MADT Type 2: Interrupt Source Override (IRQ)
struct madt_iso {
    struct madt_entry_header header;
    uint8_t  bus_source;        // Usually 0 (ISA)
    uint8_t  irq_source;        // Old IRQ's number (e.g. 1 for keyboard)
    uint32_t gsi;               // Physical input pin (GSI) on the I/O APIC
    uint16_t flags;             // Polarity and trigger (Active High/Low, Edge/Level)
} __attribute__((packed));

// structure, where stored the data found for the I/O APIC driver
struct acpi_apic_info {
    uint64_t ioapic_phys_addr;
    uint32_t ioapic_gsi_base;
    uint32_t irq_overrides[16]; // Mapping table: ISA IRQ (0..15) -> actual GSI
};

int acpi_parse_madt(void* rsdp_virt, struct acpi_apic_info* out_info);