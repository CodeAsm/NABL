// SPDX-License-Identifier: MIT
/*
 * terminal.c - Terminal interface for interacting with the hypervisor
 *
 * This file contains functions for entering and managing a terminal interface.
 *	
 * Copyright (c) 2026, CodeAsm Nico Vijlbrief
 * Authors: Nico Vijlbrief <nico.vijlbrief@outlook.com>
 * 
 */
#include "terminal.h"

 /*
 * @brief A simple terminal demo function that reads PS2 keyboard input and displays it on the screen.
 */
int terminal(int argc, char **argv)
{
	serial_print("Entering terminal mode. Type 'help' for commands.\r\n");
	
    const uint32_t char_w = 8;
    const uint32_t char_h = 8;
    uint32_t cursor_x = char_w;
    uint32_t cursor_y = 150;

    serial_print("Terminal demo started. Type characters...\r\n");

    while (1) {
        
        uint8_t scancode = ps2_read_scancode();
		
        // Skip key releases (0xF0 prefix)
        if (scancode == 0xF0) {
            ps2_read_scancode(); //this is not the way, we need a TTY and connect Terminal to TTY, which in turn has a driver for screen and keyboard
            continue;
        }

        char c = ps2_scancode_to_ascii(scancode);

        if (c == 0) {
			/*serial_print("Unmapped scancode: 0x");
			print_hex(scancode);
			serial_print("\r\n");*/
            continue; // Unmapped key, skip
        }

		if (c == '\n' || c == '\r') {
			// Handle command input here (for demo, just clear the line)
			cursor_x = char_w;
			cursor_y += char_h;
			if (cursor_y >= fb_info->height - char_h) {
				fill_screen(COLOR_WHITE);
				cursor_y = char_h;
			}
			serial_print("\r\n"); // Echo newline to serial
			continue;
		}

		if (c == '\b') {
			// Handle backspace
			if (cursor_x > char_w) {
				cursor_x -= char_w;
				draw_char(cursor_x, cursor_y, ' ', COLOR_BLACK, COLOR_WHITE);
			}
			serial_print("\b \b"); // Echo backspace to serial
			continue;
		}

		if (c == '\t') {
			// Handle tab (for demo, just move cursor)
			cursor_x += char_w * 4;
			if (cursor_x >= fb_info->width - char_w) {
				cursor_x = char_w;
				cursor_y += char_h;
			}
			if (cursor_y >= fb_info->height - char_h) {
				fill_screen(COLOR_WHITE);
				cursor_y = char_h;
			}
			serial_print("\t"); // Echo tab to serial
			continue;
		}

		if (c == ' ') {
			// Handle space (just draw it)
			draw_char(cursor_x, cursor_y, ' ', COLOR_BLACK, COLOR_WHITE);
			cursor_x += char_w;
			if (cursor_x >= fb_info->width - char_w) {
				cursor_x = char_w;
				cursor_y += char_h;
			}
			if (cursor_y >= fb_info->height - char_h) {
				fill_screen(COLOR_WHITE);
				cursor_y = char_h;
			}
			serial_print(" "); // Echo space to serial
			continue;
		}
        // Draw character
        draw_char(cursor_x, cursor_y, c, COLOR_BLACK, COLOR_WHITE);
        cursor_x += char_w;

        // Check if we've gone past the right edge
        if (cursor_x >= fb_info->width - char_w) {
            cursor_x = char_w;
            cursor_y += char_h;
        }

        // Check if we've gone past the bottom edge
        if (cursor_y >= fb_info->height - char_h) {
            // Clear screen and restart from top
            fill_screen(COLOR_WHITE);
			// draw_string(10, 10, "Input Test", COLOR_BLACK, COLOR_WHITE);
            cursor_x = char_w;
            cursor_y = char_h;
        }

        // Echo to serial for debugging
        serial_write(c);

        // Halt CPU but maintain interrupts for keyboard input
        //halt();
    }
	return 0;
}

/*TODO: 1 - Handle various TTY (also determine name)
        2 - Debug options
		3 - Command parsing and execution
			a - Clear screen
			b - Reboot
			c - Help	
			d - System info
			e - Reset terminal
*/