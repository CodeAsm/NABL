#include <stdint.h>

#define COM1 0x3F8
#define KERNEL_LOAD_ADDR 0x100000

static inline void outb(uint16_t port, uint8_t value)
{
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

void serial_init()
{
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x80);
    outb(COM1 + 0, 0x03);
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);
    outb(COM1 + 2, 0xC7);
    outb(COM1 + 4, 0x0B);
}

void serial_write(char c)
{
    while ((*(volatile uint8_t*)(COM1 + 5) & 0x20) == 0);
    outb(COM1, c);
}

void serial_print(const char* str)
{
    while (*str)
        serial_write(*str++);
}

void print_hex(uint64_t value)
{
    const char hex[] = "0123456789ABCDEF";
    serial_print("0x");
    for (int i = 60; i >= 0; i -= 4) {
        serial_write(hex[(value >> i) & 0xF]);
    }
}

void kernel_main()
{
    serial_init();
    serial_print("=== Test 001: Build Train ===\r\n");
    serial_print("Kernel started at: ");
    print_hex(KERNEL_LOAD_ADDR);
    serial_print("\r\n");
    serial_print("SUCCESS: Build train test passed!\r\n");
    serial_print("Exiting...\r\n");
    
    // Exit gracefully - return to bootloader
    return;
}