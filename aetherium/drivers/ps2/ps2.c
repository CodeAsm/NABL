// SPDX-License-Identifier: MIT
/*
 * ps2.c - PS2 keyboard driver implementation
 *
 * This file contains functions for reading PS2 keyboard scancodes and converting them to ASCII.
 *	
 * Copyright (c) 2026, CodeAsm Nico Vijlbrief
 * Authors: Nico Vijlbrief <nico.vijlbrief@outlook.com>
 * 
 */
#include "ps2.h"
#include "../../helper/util.h"
#include "../../helper/graphics/graphics.h"
#include "../../drivers/serial/serial.h"
#include "../../drivers/pci/pci.h"
#include "../../drivers/pci/video/qemuvga.h"

// PS2 keyboard reading
uint8_t ps2_read_scancode(void)
{
    const uint16_t PS2_STATUS_PORT = 0x64;
    const uint16_t PS2_DATA_PORT = 0x60;

    // Wait for data to be available
    while ((inb(PS2_STATUS_PORT) & 0x01) == 0);

    return inb(PS2_DATA_PORT);
}

// Simple PS2 scancode to ASCII conversion (US layout, unshifted)
char ps2_scancode_to_ascii(uint8_t scancode)
{
    // Basic US keyboard layout (non-shift)
    const char scancode_map[] = {
        0,    0,   '1', '2', '3', '4', '5', '6',  // 0x00-0x07
        '7',  '8', '9', '0', '-', '=',   0,   0,  // 0x08-0x0F
        'q',  'w', 'e', 'r', 't', 'y', 'u', 'i',  // 0x10-0x17
        'o',  'p', '[', ']',   0,   0, 'a', 's',  // 0x18-0x1F
        'd',  'f', 'g', 'h', 'j', 'k', 'l', ';',  // 0x20-0x27
        '\'', '`',  0, '\\', 'z', 'x', 'c', 'v',  // 0x28-0x2F
        'b',  'n', 'm', ',', '.', '/',  0,   0,  // 0x30-0x37
        ' ',  0,   0,   0,   0,   0,   0,   0,   // 0x38-0x3F (0x39 = space)
    };

    if (scancode < sizeof(scancode_map)) {
        return scancode_map[scancode];
    }

    return 0;
}

// On-screen keyboard demo: read and display typed characters
void keyboard_type_demo(void)
{
    const uint32_t char_w = 16;
    const uint32_t char_h = 16;
    uint32_t cursor_x = 10;
    uint32_t cursor_y = 50;

    serial_print("PS2 Keyboard demo started. Type characters...\r\n");

    while (1) {
        
        uint8_t scancode = ps2_read_scancode();
		
        // Skip key releases (0xF0 prefix)
        if (scancode == 0xF0) {
            ps2_read_scancode();
            continue;
        }

        char c = ps2_scancode_to_ascii(scancode);

        if (c == 0) {
            continue; // Unmapped key, skip
        }

        // Draw character
        draw_char(cursor_x, cursor_y, c, COLOR_WHITE, COLOR_DARK_PURPLE);
        cursor_x += char_w;

        // Check if we've gone past the right edge
        if (cursor_x >= fb_info->width - char_w) {
            cursor_x = 10;
            cursor_y += char_h;
        }

        // Check if we've gone past the bottom edge
        if (cursor_y >= fb_info->height - char_h) {
            // Clear screen and restart from top
            fill_screen(COLOR_BLUE);
            draw_string(10, 10, "Input Test", COLOR_WHITE, COLOR_BLACK);
            cursor_x = 10;
            cursor_y = 50;
        }

        // Echo to serial for debugging
        serial_write(c);

        // Halt CPU but maintain interrupts for keyboard input
        asm volatile("hlt");
    }
}

int find_keyboard(void)
{
	 serial_print("Scanning PS2/i2c or USB bus for keyboard device...\r\n");
	
	// PS2 keyboard controller ports (standard on QEMU PC emulation)
	const uint16_t PS2_DATA_PORT = 0x60;
	const uint16_t PS2_STATUS_PORT = 0x64;
	const uint16_t PS2_CMD_PORT = 0x64;
	
	// Read keyboard controller status
	uint8_t status = inb(PS2_STATUS_PORT);
	
	// Check if keyboard is present (if we can read status without hanging)
	// Bit 0: Output buffer status (1 = data available)
	// Bit 1: Input buffer status (1 = input buffer full)
	if (status != 0xFF && status != 0x00) {
		serial_print("PS2 Keyboard detected\r\n");
		keyboard_type_demo();
		return 1;
	}
	
	serial_print("No PS2 keyboard found\r\n");


    serial_print("Scanning PCI bus for USB Host Controllers...\r\n");

    usb_scan_ctx_t scan = { .found_usb_host = 0 };
    //pci_scan_devices(pci_find_usb_host_cb, &scan);

    if (!scan.found_usb_host) {
        serial_print("No USB Host Controller found\r\n");
        return 0;
    }

    serial_print("USB host controller(s) detected; USB keyboard enumeration not implemented yet\r\n");
    return 1;
}