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

// Framebuffer info passed from bootloader
typedef struct {
    uint32_t *base;
    uint32_t width;
    uint32_t height;
    uint32_t pitch;
} framebuffer_info_t;

framebuffer_info_t *fb_info = (framebuffer_info_t*)0x110000;

void draw_pixel(uint32_t x, uint32_t y, uint32_t color)
{
    if (fb_info->base && x < fb_info->width && y < fb_info->height) {
        uint32_t *pixel = (uint32_t*)((uint8_t*)fb_info->base + y * fb_info->pitch + x * 4);
        *pixel = color;
    }
}

void fill_screen(uint32_t color)
{
    for (uint32_t y = 0; y < fb_info->height; y++) {
        for (uint32_t x = 0; x < fb_info->width; x++) {
            draw_pixel(x, y, color);
        }
    }
}

void kernel_main()
{
    serial_init();
    serial_print("=== Test 002: Framebuffer ===\r\n");
    serial_print("Kernel started at: 0x0000000000100000\r\n");

    if (fb_info->base != 0) {
        serial_print("Framebuffer detected!\r\n");
        serial_print("SUCCESS: Framebuffer test passed!\r\n");

        // Draw green screen to show framebuffer works
        fill_screen(0x0000FF00);

        serial_print("Green screen displayed. Halting...\r\n");
    } else {
        serial_print("FAILED: No framebuffer available\r\n");
    }

    while (1)
        __asm__("hlt");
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
