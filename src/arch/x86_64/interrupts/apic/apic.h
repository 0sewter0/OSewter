#pragma once

#include <stdint.h>

// MSR registers
#define IA32_APIC_BASE_MSR          0x1B
#define IA32_APIC_BASE_MSR_BSP      (1 << 8)   // flag: is the kernel Bootstrap processor
#define IA32_APIC_BASE_MSR_X2APIC   (1 << 10)  // flag: x2APIC
#define IA32_APIC_BASE_MSR_ENABLE   (1 << 11)  // flag: turning on APIC
#define IA32_APIC_BASE_MSR_BASE_MASK 0xFFFFF000 // Mask for extracting the physical address

// MMIO offsets of the registers
#define LAPIC_REG_ID                0x0020  /* APIC ID Register */
#define LAPIC_REG_VERSION           0x0030  /* APIC Version Register */
#define LAPIC_REG_TPR               0x0080  /* Task Priority Register */
#define LAPIC_REG_APR               0x0090  /* Arbitration Priority Register */
#define LAPIC_REG_PPR               0x00A0  /* Processor Priority Register */
#define LAPIC_REG_EOI               0x00B0  /* End of Interrupt Register */
#define LAPIC_REG_RRD               0x00C0  /* Remote Read Register */
#define LAPIC_REG_LDR               0x00D0  /* Logical Destination Register */
#define LAPIC_REG_DFR               0x00E0  /* Destination Format Register */
#define LAPIC_REG_SPURIOUS          0x00F0  /* Spurious Interrupt Vector Register */
#define LAPIC_REG_ISR_BASE          0x0100  /* In-Service Register (0x100 - 0x170, 8 registers) */
#define LAPIC_REG_TMR_BASE          0x0180  /* Trigger Mode Register (0x180 - 0x1F0, 8 registers) */
#define LAPIC_REG_IRR_BASE          0x0200  /* Interrupt Request Register (0x200 - 0x270, 8 registers) */
#define LAPIC_REG_ERR_STATUS        0x0280  /* Error Status Register */
#define LAPIC_REG_LVT_CMCI          0x02F0  /* LVT LMR (Corrected Machine Check Interrupt) */
#define LAPIC_REG_ICR_LOW           0x0300  /* Interrupt Command Register [0:31] (for IPI interrupts) */
#define LAPIC_REG_ICR_HIGH          0x0310  /* Interrupt Command Register [32:63] */
#define LAPIC_REG_LVT_TIMER         0x0320  /* LVT Timer Register */
#define LAPIC_REG_LVT_THERMAL       0x0330  /* LVT Thermal Sensor Register */
#define LAPIC_REG_LVT_PERF          0x0340  /* LVT Performance Monitor Register */
#define LAPIC_REG_LVT_LINT0         0x0350  /* LVT Local Interrupt 0 Register */
#define LAPIC_REG_LVT_LINT1         0x0360  /* LVT Local Interrupt 1 Register */
#define LAPIC_REG_LVT_ERROR         0x0370  /* LVT Error Register */
#define LAPIC_REG_TIMER_INIT        0x0380  /* Timer Initial Count Register */
#define LAPIC_REG_TIMER_CURRENT     0x0390  /* Timer Current Count Register */
#define LAPIC_REG_TIMER_DIV         0x03E0  /* Timer Divide Configuration Register */


// Bits for the Spurious Interrupt Vector Register
#define LAPIC_SPURIOUS_ENABLE       (1 << 8)   // turning on Local APIC

// Bits for LVT (Local Vector Table) registers
#define LAPIC_LVT_MASKED            (1 << 16)  // turn off the interrupt 
#define LAPIC_LVT_DLV_FIXED         (0 << 8)   /* Delivery Mode: Fixed */
#define LAPIC_LVT_DLV_NMI           (4 << 8)   /* Delivery Mode: NMI (для LINT0/LINT1) */
#define LAPIC_LVT_TM_PERIODIC       (1 << 17)  // Timer set 
#define LAPIC_LVT_TM_ONESHOT        (0 << 17)

#define LAPIC_TIMER_DIV_16          0x3


void apic_init(void);
void apic_eoi(void);
uint32_t apic_get_id(void);
void apic_timer_init(uint8_t vector, uint32_t frequency_hz);