// SPDX-License-Identifier: MIT
/*
 * monitor.c - Main functions for monitoring and debugging the hypervisor
 *
 * This file contains functions for monitoring the hypervisor's state and debugging output.
 * It will include functions for printing CPU information, memory usage, and other diagnostics.
 * From here the debugger can be shown or the terminal monitor can be entered.
 *	
 * Copyright (c) 2026, CodeAsm Nico Vijlbrief
 * Authors: Nico Vijlbrief <nico.vijlbrief@outlook.com>
 * 
 */
#include "monitor.h"


void monitor_init(void) {
	// Initialize any necessary data structures or state for the monitor
	
	// TODO: Graphics operations disabled until paging is set up
	// fill_screen(COLOR_BLACK);
	// Draw text using the font
	// draw_string(10, 10, "Aetherium Hypervisor + VM", COLOR_WHITE, COLOR_BLACK);
	// draw_string(10, 30, "Initializing...", COLOR_WHITE, COLOR_BLACK);

	// Initialize graphics if framebuffer is available
	if (fb_info && fb_info->base) {
		fill_screen(COLOR_BLACK);
		// Draw text using the font
		draw_string(10, 10, "Aetherium Hypervisor + VM", COLOR_WHITE, COLOR_BLACK);
		draw_string(10, 30, "Initializing...", COLOR_WHITE, COLOR_BLACK);
	}
	
	return;
}

void monitor_print_cpu_info(void) {
	// Retrieve and print CPU information

	// TODO: Graphics operations disabled until paging is set up
	// draw_string(10, 60, "CPU Information ...", COLOR_WHITE, COLOR_BLACK);
	cpu_info_t *cpu_info = getcpu();

	if (cpu_info) {
		serial_print("CPU information retrieved successfully.\n");
		serial_print("CPU Vendor: ");
		serial_print(cpu_info->vendor);
		serial_print("\nCPU Brand: ");
		serial_print(cpu_info->brand);
		serial_print("\nCPU Features: 0x");
		char hex_buffer[9];
		for (int i = 0; i < 8; i++) {
			hex_buffer[i] = "0123456789ABCDEF"[(cpu_info->features >> (28 - i * 4)) & 0xF];
		}
		hex_buffer[8] = '\0';
		serial_print(hex_buffer);
		serial_print("\n");
		
		// TODO: Graphics operations disabled until paging is set up
		// draw_string(10, 60, "CPU Information:", COLOR_WHITE, COLOR_BLACK);
		// draw_string(10, 80, "Vendor: ", COLOR_WHITE, COLOR_BLACK);
		// draw_string(200, 80, cpu_info->vendor, COLOR_WHITE, COLOR_BLACK);
		// draw_string(10, 100, "Brand: ", COLOR_WHITE, COLOR_BLACK);
		// draw_string(200, 100, cpu_info->brand, COLOR_WHITE, COLOR_BLACK);
		// draw_string(10, 120, "Features: 0x", COLOR_WHITE, COLOR_BLACK);
		// draw_string(200, 120, hex_buffer, COLOR_WHITE, COLOR_BLACK);

	}

}

void monitor_print_memory_usage(void) {
	// Retrieve and print memory usage information
}

void monitor_enter_debugger(void) {
	// Enter the hypervisor's built-in debugger
	monitor_print_cpu_info();
	// TODO: Keyboard operations disabled until paging is set up
	// find_keyboard();
	// keyboard_type_demo();
	serial_print("Debugger entered. Graphics and keyboard input disabled until paging is set up.\n");
}

void monitor_enter_terminal(void) {
	// Enter a terminal interface for interacting with the hypervisor
}

