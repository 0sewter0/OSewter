#pragma once
#include <stdint.h>
#include <stddef.h>

void outb(uint16_t port, uint8_t val);

void serial_init(void);

void serial_putc(char c);

void serial_print(const char* str);
