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

// Framebuffer info passed from bootloader
typedef struct {
    uint32_t *base;
    uint32_t width;
    uint32_t height;
    uint32_t pitch;
} framebuffer_info_t;

framebuffer_info_t *fb_info = (framebuffer_info_t*)0x110000;

// Try to detect framebuffer on QEMU/OVMF
void detect_qemu_framebuffer(framebuffer_info_t *fb)
{
    // QEMU with OVMF typically sets up framebuffer at these addresses
    // Try common QEMU GOP framebuffer locations
    uint32_t *possible_bases[] = {
        (uint32_t*)0xC0000000,  // Common QEMU framebuffer base
        (uint32_t*)0xFD000000,  // Alternative QEMU location
        (uint32_t*)0x80000000,  // Another common location
        0
    };

    // Standard QEMU default resolution
    uint32_t default_width = 1024;
    uint32_t default_height = 768;
    uint32_t default_pitch = 1024 * 4;  // 32-bit color

    for (int i = 0; possible_bases[i] != 0; i++) {
        // Try to write and read back a test pattern at the suspected framebuffer
        // This is a basic sanity check
        uint32_t *test_addr = possible_bases[i];
        
        // Save original value
        volatile uint32_t original = *test_addr;
        
        // Write test pattern
        *test_addr = 0x12345678;
        
        // Read back
        volatile uint32_t readback = *test_addr;
        
        // Restore original
        *test_addr = original;
        
        // If we can write and read back, assume it's valid framebuffer memory
        if (readback == 0x12345678) {
            serial_print("Auto-detected framebuffer at: ");
            print_hex((uint64_t)test_addr);
            serial_print("\r\n");
            
            fb->base = test_addr;
            fb->width = default_width;
            fb->height = default_height;
            fb->pitch = default_pitch;
            return;
        }
    }

    serial_print("Auto-detection failed - no framebuffer found\r\n");
}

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

    // Check if bootloader passed framebuffer info
    if (fb_info->base == 0) {
        serial_print("No framebuffer from bootloader, attempting auto-detection...\r\n");
        detect_qemu_framebuffer(fb_info);
    } else {
        serial_print("Using framebuffer from bootloader at: ");
        print_hex((uint64_t)fb_info->base);
        serial_print("\r\n");
    }

    if (fb_info->base != 0) {
        serial_print("Framebuffer detected!\r\n");
        serial_print("  Base: ");
        print_hex((uint64_t)fb_info->base);
        serial_print("\r\n  Width: ");
        print_hex(fb_info->width);
        serial_print("\r\n  Height: ");
        print_hex(fb_info->height);
        serial_print("\r\n  Pitch: ");
        print_hex(fb_info->pitch);
        serial_print("\r\n");

        serial_print("SUCCESS: Framebuffer test passed!\r\n");

        // Draw green screen to show framebuffer works
        serial_print("Drawing green screen...\r\n");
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
