// SPDX-License-Identifier: MIT
/*
 * qemuvga.c - QEMU VGA driver implementation
 *
 * This driver detects the QEMU VGA device on the PCI bus, sets a video mode using Bochs VBE, 
 * and provides basic drawing functions. It also fills in framebuffer information for use by 
 * the rest of the kernel.
 * 
 * Copyright (c) 2026, CodeAsm Nico Vijlbrief
 * Authors: Nico Vijlbrief <nico.vijlbrief@outlook.com>
 * 
 */
#include "qemuvga.h"


/**
 * @brief Find the QEMU VGA device on the PCI bus. (Vendor: 0x1234, Device: 0x1111)
 * @param bus_out Pointer to store the bus number of the found device.
 * @param slot_out Pointer to store the slot number of the found device.
 * @return 1 if found, 0 otherwise.
 */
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


/**
 * @brief Write a value to a Bochs VBE register.
 * @param index Index of the register to write.
 * @param value Value to write to the register.
 */
void vbe_write(uint16_t index, uint16_t value)
{
    outw(VBE_DISPI_IOPORT_INDEX, index);
    outw(VBE_DISPI_IOPORT_DATA, value);
}

/**
 * @brief Read a value from a Bochs VBE register.
 * @param index Index of the register to read.
 * @return Value read from the register.
 */
uint16_t vbe_read(uint16_t index)
{
    outw(VBE_DISPI_IOPORT_INDEX, index);
    return inw(VBE_DISPI_IOPORT_DATA);
}

// Set video mode using Bochs VBE
/**
 * @brief Set the video mode using Bochs VBE.
 * @param width Width of the video mode.
 * @param height Height of the video mode.
 * @param bpp Bits per pixel of the video mode.
 */
void bochs_set_mode(uint16_t width, uint16_t height, uint16_t bpp)
{
    serial_print("Setting Bochs VBE mode: width=x");
    print_hex(width);
    serial_print(" height=x");
    print_hex(height);
    serial_print(" bpp=x");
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
    
    serial_print("VBE mode set confirmed: xRes=");
    print_hex(check_xres);
    serial_print(" yRes=");
    print_hex(check_yres);
    serial_print(" bpp=x");
    print_hex(check_bpp);
    serial_print("\r\n");
}

/**
 * Initialize QEMU video driver and set up framebuffer information.
 * 
 * @param fb Pointer to framebuffer_info_t struct
 * @return 1 on success, 0 on failure
 */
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

/**
 * @brief Draw a pixel on the screen at (x, y) with the specified color.
 * 
 * @param x	X coordinate of the pixel
 * @param y	Y coordinate of the pixel
 * @param color (ARGB format, graphics.h contains macros that can be used)
 */
void draw_pixel(uint32_t x, uint32_t y, uint32_t color)
{
    if (fb_info->base && x < fb_info->width && y < fb_info->height) {
        uint32_t *pixel = (uint32_t*)((uint8_t*)fb_info->base + y * fb_info->pitch + x * 4);
        *pixel = color;
    }
}

/**
 * @brief Fill the screen with a solid color.
 * 
 * @param color (ARGB format, graphics.h contains macros that can be used)
 */
void fill_screen(uint32_t color)
{
    for (uint32_t y = 0; y < fb_info->height; y++) {
        for (uint32_t x = 0; x < fb_info->width; x++) {
            draw_pixel(x, y, color);
        }
    }
}

/**
 * @brief Draw a rectangle on the screen.
 * 
 * @param x		X coordinate of the top-left corner
 * @param y		Y coordinate of the top-left corner
 * @param width		Width of the rectangle
 * @param height		Height of the rectangle
 * @param color		ARGB format color
 */
void draw_rect(uint32_t x, uint32_t y, uint32_t width, uint32_t height, uint32_t color)
{
    for (uint32_t py = y; py < y + height && py < fb_info->height; py++) {
        for (uint32_t px = x; px < x + width && px < fb_info->width; px++) {
            draw_pixel(px, py, color);
        }
    }
}

/**
 * @brief Draw a character on the screen using the 8x8 font.
 * 
 * @param x			X coordinate of the top-left corner of the character
 * @param y			Y coordinate of the top-left corner of the character
 * @param c			ASCII character to draw
 * @param fg_color	Foreground color (ARGB format)
 * @param bg_color	Background color (ARGB format)
 */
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

/**
 * @brief Draw a string of text on the screen.
 * 
 * @param x			X coordinate of the top-left corner of the first character
 * @param y			Y coordinate of the top-left corner of the first character
 * @param str		Null-terminated string to draw
 * @param fg_color	Foreground color (ARGB format)
 * @param bg_color	Background color (ARGB format)
 */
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
