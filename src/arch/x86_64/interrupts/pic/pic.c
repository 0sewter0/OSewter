#include "pic.h"
#include "drivers/serial.h"

void turn_off_pic() {
    outb(0x21, 0xFF);
    outb(0xA1, 0xFF);
}