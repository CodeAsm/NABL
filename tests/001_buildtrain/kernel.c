#include <stdint.h>

#define COM1 0x3F8
#define KERNEL_LOAD_ADDR 0x100000

static inline void outb(uint16_t port, uint8_t value)
{
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port)
{
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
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
    while ((inb(COM1 + 5) & 0x20) == 0);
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
    serial_print("Kernel entry reached successfully.\r\n");
}

/* Place this symbol first in the kernel image so bootloader jump lands here. */
__attribute__((section(".text.start")))
void kernel_entry(void)
{
    kernel_main();

    for (;;) {
        __asm__ volatile ("hlt");
    }
}