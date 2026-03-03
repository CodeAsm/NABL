#include <stdint.h>
#include "graphics.h"

#define COM1 0x3F8
#define KERNEL_LOAD_ADDR 0x100000

// PCI configuration ports
#define PCI_CONFIG_ADDRESS 0xCF8
#define PCI_CONFIG_DATA    0xCFC

// Bochs VBE registers
#define VBE_DISPI_IOPORT_INDEX 0x01CE
#define VBE_DISPI_IOPORT_DATA  0x01CF

#define VBE_DISPI_INDEX_ID     0x0
#define VBE_DISPI_INDEX_XRES   0x1
#define VBE_DISPI_INDEX_YRES   0x2
#define VBE_DISPI_INDEX_BPP    0x3
#define VBE_DISPI_INDEX_ENABLE 0x4
#define VBE_DISPI_INDEX_BANK   0x5
#define VBE_DISPI_INDEX_VIRT_WIDTH  0x6
#define VBE_DISPI_INDEX_VIRT_HEIGHT 0x7
#define VBE_DISPI_INDEX_X_OFFSET    0x8
#define VBE_DISPI_INDEX_Y_OFFSET    0x9

#define VBE_DISPI_DISABLED 0x00
#define VBE_DISPI_ENABLED  0x01
#define VBE_DISPI_LFB_ENABLED 0x40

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

static inline void outw(uint16_t port, uint16_t value)
{
    __asm__ volatile ("outw %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint16_t inw(uint16_t port)
{
    uint16_t value;
    __asm__ volatile ("inw %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static inline void outl(uint16_t port, uint32_t value)
{
    __asm__ volatile ("outl %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint32_t inl(uint16_t port)
{
    uint32_t value;
    __asm__ volatile ("inl %1, %0" : "=a"(value) : "Nd"(port));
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

// PCI Configuration Space Access
uint32_t pci_read(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset)
{
    uint32_t address = (1U << 31) |          // Enable bit
                       ((uint32_t)bus << 16) |
                       ((uint32_t)slot << 11) |
                       ((uint32_t)func << 8) |
                       (offset & 0xFC);
    
    outl(PCI_CONFIG_ADDRESS, address);
    return inl(PCI_CONFIG_DATA);
}

// Find QEMU VGA device (Vendor: 0x1234, Device: 0x1111)
int find_qemu_vga(uint8_t *bus_out, uint8_t *slot_out)
{
    serial_print("Scanning PCI bus for QEMU VGA (0x1234:0x1111)...\r\n");
    
    for (uint16_t bus = 0; bus < 256; bus++) {
        for (uint8_t slot = 0; slot < 32; slot++) {
            uint32_t vendor_device = pci_read(bus, slot, 0, 0x00);
            uint16_t vendor = vendor_device & 0xFFFF;
            uint16_t device = (vendor_device >> 16) & 0xFFFF;
            
            // Skip if no device present
            if (vendor == 0xFFFF) {
                continue;
            }
            
            // Check for QEMU VGA
            if (vendor == 0x1234 && device == 0x1111) {
                serial_print("QEMU VGA found at bus=");
                print_hex(bus);
                serial_print(" slot=");
                print_hex(slot);
                serial_print("\r\n");
                
                *bus_out = bus;
                *slot_out = slot;
                return 1;
            }
        }
    }
    
    serial_print("QEMU VGA not found on PCI bus\r\n");
    return 0;
}

// Read BAR0 (framebuffer base address)
uint32_t get_bar0(uint8_t bus, uint8_t slot)
{
    uint32_t bar0 = pci_read(bus, slot, 0, 0x10);
    
    // BAR0 bit 0-3 contain flags; clear them to get base address
    bar0 &= 0xFFFFFFF0;
    
    serial_print("BAR0 (framebuffer base): ");
    print_hex(bar0);
    serial_print("\r\n");
    
    return bar0;
}

// Bochs VBE register write
void vbe_write(uint16_t index, uint16_t value)
{
    outw(VBE_DISPI_IOPORT_INDEX, index);
    outw(VBE_DISPI_IOPORT_DATA, value);
}

// Bochs VBE register read
uint16_t vbe_read(uint16_t index)
{
    outw(VBE_DISPI_IOPORT_INDEX, index);
    return inw(VBE_DISPI_IOPORT_DATA);
}

// Set video mode using Bochs VBE
void bochs_set_mode(uint16_t width, uint16_t height, uint16_t bpp)
{
    serial_print("Setting Bochs VBE mode: ");
    print_hex(width);
    serial_print("x");
    print_hex(height);
    serial_print("x");
    print_hex(bpp);
    serial_print("\r\n");
    
    // Disable VBE
    vbe_write(VBE_DISPI_INDEX_ENABLE, VBE_DISPI_DISABLED);
    
    // Set resolution and color depth
    vbe_write(VBE_DISPI_INDEX_XRES, width);
    vbe_write(VBE_DISPI_INDEX_YRES, height);
    vbe_write(VBE_DISPI_INDEX_BPP, bpp);
    
    // Enable VBE with LFB (Linear Frame Buffer)
    vbe_write(VBE_DISPI_INDEX_ENABLE, VBE_DISPI_ENABLED | VBE_DISPI_LFB_ENABLED);
    
    // Verify settings
    uint16_t check_xres = vbe_read(VBE_DISPI_INDEX_XRES);
    uint16_t check_yres = vbe_read(VBE_DISPI_INDEX_YRES);
    uint16_t check_bpp = vbe_read(VBE_DISPI_INDEX_BPP);
    
    serial_print("VBE mode set confirmed: ");
    print_hex(check_xres);
    serial_print("x");
    print_hex(check_yres);
    serial_print("x");
    print_hex(check_bpp);
    serial_print("\r\n");
}

// Initialize QEMU video driver (replaces detect_qemu_framebuffer)
int init_qemu_video(framebuffer_info_t *fb)
{
    uint8_t bus, slot;
    
    // Find QEMU VGA on PCI bus
    if (!find_qemu_vga(&bus, &slot)) {
        serial_print("FAILED: QEMU VGA device not found\r\n");
        return 0;
    }
    
    // Read framebuffer base address from BAR0
    uint32_t fb_base = get_bar0(bus, slot);
    
    if (fb_base == 0) {
        serial_print("FAILED: Invalid BAR0 address\r\n");
        return 0;
    }
    
    // Set desired video mode via Bochs VBE
    uint16_t width = 1024;
    uint16_t height = 768;
    uint16_t bpp = 32;
    
    bochs_set_mode(width, height, bpp);
    
    // Fill framebuffer info structure
    fb->base = (uint32_t*)(uint64_t)fb_base;
    fb->width = width;
    fb->height = height;
    fb->pitch = width * (bpp / 8);  // For 32bpp: 1024 * 4 = 4096
    
    serial_print("QEMU video driver initialized successfully!\r\n");
    serial_print("  Base: ");
    print_hex(fb_base);
    serial_print("\r\n  Width: ");
    print_hex(width);
    serial_print("\r\n  Height: ");
    print_hex(height);
    serial_print("\r\n  Pitch: ");
    print_hex(fb->pitch);
    serial_print("\r\n");
    
    return 1;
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

void draw_rect(uint32_t x, uint32_t y, uint32_t width, uint32_t height, uint32_t color)
{
    for (uint32_t py = y; py < y + height && py < fb_info->height; py++) {
        for (uint32_t px = x; px < x + width && px < fb_info->width; px++) {
            draw_pixel(px, py, color);
        }
    }
}

void draw_char(uint32_t x, uint32_t y, char c, uint32_t fg_color, uint32_t bg_color)
{
    const uint32_t scale = 2;

    if (c < 32 || c > 127) {
        c = 32; // Replace non-printable with space
    }
    
    const uint8_t *glyph = font_8x8[c - 32];
    
    for (int row = 0; row < 8; row++) {
        uint8_t bits = glyph[row];
        for (int col = 0; col < 8; col++) {
            uint32_t color = (bits & (1 << col)) ? fg_color : bg_color;

            for (uint32_t dy = 0; dy < scale; dy++) {
                for (uint32_t dx = 0; dx < scale; dx++) {
                    uint32_t pixel_x = x + ((uint32_t)col * scale) + dx;
                    uint32_t pixel_y = y + ((uint32_t)row * scale) + dy;
                    draw_pixel(pixel_x, pixel_y, color);
                }
            }
        }
    }
}

void draw_string(uint32_t x, uint32_t y, const char *str, uint32_t fg_color, uint32_t bg_color)
{
    const uint32_t char_w = 16;
    const uint32_t char_h = 16;
    uint32_t cursor_x = x;
    uint32_t cursor_y = y;
    
    while (*str) {
        if (*str == '\n') {
            cursor_x = x;
            cursor_y += char_h;
        } else if (*str == '\r') {
            cursor_x = x;
        } else {
            draw_char(cursor_x, cursor_y, *str, fg_color, bg_color);
            cursor_x += char_w;
            
            // Simple line wrap
            if (cursor_x >= fb_info->width - char_w) {
                cursor_x = x;
                cursor_y += char_h;
            }
        }
        str++;
    }
}

void kernel_main()
{
    serial_init();
    serial_print("=== Test 003: QEMU VGA Driver ===\r\n");
    serial_print("Kernel started at: 0x0000000000100000\r\n");

    // Initialize QEMU video driver using PCI enumeration
    serial_print("Initializing QEMU video driver...\r\n");
    
    if (!init_qemu_video(fb_info)) {
        serial_print("FAILED: Could not initialize video driver\r\n");
        while (1) __asm__("hlt");
    }

    // Clear screen to dark blue
    serial_print("Clearing screen to dark blue...\r\n");
    fill_screen(COLOR_BLUE);

    // Draw test pattern
    serial_print("Drawing test pattern...\r\n");
    
    // White square at top-left
    draw_rect(100, 100, 100, 100, COLOR_WHITE);
    
    // Red square at top-right
    draw_rect(824, 100, 100, 100, COLOR_RED);
    
    // Green square at bottom-left
    draw_rect(100, 568, 100, 100, COLOR_GREEN);
    
    // Yellow square at bottom-right
    draw_rect(824, 568, 100, 100, COLOR_YELLOW);
    
    // Cyan vertical line down center
    for (uint32_t y = 0; y < 768; y++) {
        draw_pixel(512, y, COLOR_CYAN);
    }
    
    // Magenta horizontal line across middle
    for (uint32_t x = 0; x < 1024; x++) {
        draw_pixel(x, 384, COLOR_MAGENTA);
    }
    
    // Draw text using the font
    draw_string(300, 300, "QEMU VGA Driver\nPCI + Bochs VBE", COLOR_WHITE, COLOR_BLACK);

    serial_print("Test pattern complete!\r\n");
    serial_print("You should see:\r\n");
    serial_print("  - Dark blue background\r\n");
    serial_print("  - White, red, green, yellow squares at corners\r\n");
    serial_print("  - Cyan vertical line (center)\r\n");
    serial_print("  - Magenta horizontal line (middle)\r\n");
    serial_print("  - White text on black background\r\n");
    serial_print("Halting...\r\n");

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
