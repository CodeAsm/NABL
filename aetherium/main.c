// SPDX-License-Identifier: MIT
/*
 * main.c - Main entry point for the Aetherium Hypervisor
 *
 * This file contains the main entry point and initialization functions.
 *	
 * Copyright (c) 2026, CodeAsm Nico Vijlbrief
 * Authors: Nico Vijlbrief <nico.vijlbrief@outlook.com>
 * 
 */

#include <stdint.h>
#include "main.h"

framebuffer_info_t *fb_info = (framebuffer_info_t*)0x110000;

// Aetherium Hypervisor Kernel - Main Entry Point

//TODO

//- Fase 0: Fundament (boot + kernel readiness)
// Long mode kernel stabiel krijgen (paging, IDT, GDT)
// Memory manager (page allocator + phys/virt mapping)
// Basis interrupt handling (exceptions + IRQ routing)
// Timer (APIC of PIT, maakt niet uit voor nu)
// Debug output (serial of framebuffer)

void kernel_main( BootInfo *boot_info)
{
    serial_init();
	// Validate boot magic
	if (boot_info->loader_magic != 0x4E41424C) { // "NABL" in little-endian
		serial_print("Invalid bootloader magic! Expected 'NABL'.\n");
		return;
	}
	
	if (boot_info->system_table == 0) {
		serial_print("UEFI System Table pointer is null!\n");
		return;
	}

	if (boot_info->cmdline == 0) {
		serial_print("Kernel command line pointer is null!\n");
		return;
	}

	// Check protocol version
	if (boot_info->version < 1) {
		serial_print("Invalid bootloader version! Expected at least 1.\n");
		return;
	}
	serial_print("Bootloader magic and version validated successfully.\n");

	// Print kernel command line
	serial_print("Kernel command line: ");
	uint16_t *cmdline = boot_info->cmdline;
	while (*cmdline) {
		serial_write(*cmdline++);
	}
	serial_print("\n");	

	serial_print("Boot info summary:\n");
	serial_write_status("Memory map provided by bootloader", boot_info->memory_map != 0);
	if (boot_info->framebuffer_info) {
		serial_print("Framebuffer info provided by bootloader:\n");
		framebuffer_info_t *fb = (framebuffer_info_t *)boot_info->framebuffer_info;
		serial_print("  Resolution: ");
		
		// Print width
		uint32_t w = fb->width;
		uint32_t divisor = 1;
		while (divisor <= w / 10) divisor *= 10;
		while (divisor > 0) {
			serial_write('0' + (w / divisor));
			w %= divisor;
			divisor /= 10;
		}
		
		serial_write('x');
		
		// Print height
		uint32_t h = fb->height;
		divisor = 1;
		while (divisor <= h / 10) divisor *= 10;
		while (divisor > 0) {
			serial_write('0' + (h / divisor));
			h %= divisor;
			divisor /= 10;
		}
		
		serial_write('\n');
	

	} else {
		//Defined in photon.c; used by drawing helpers in qemuvga.c
		//extern framebuffer_info_t *fb_info;
		//TODO fix drivers and defaults
		if (!init_qemu_video(fb_info)) {
			serial_write_status("Framebuffer setup via video driver", 0);
			while (1) __asm__("hlt");
		}else
		{
			serial_write_status("Framebuffer info provided by bootloader", boot_info->framebuffer_info != 0);
		}
		//we can still continue even if the bootloader didn't provide framebuffer info, as long as our video driver initializes it successfully.
		serial_write_status("Framebuffer setup via video driver", 1);
	
	}
	serial_write_status("ACPI table provided by bootloader", boot_info->acpi_table != 0);
	serial_write_status("UEFI System Table available", boot_info->system_table != 0);

	cpu_info_t *cpu_info = getcpu();

	//TODO Ugly direct draw... need specific libs for this
    fill_screen(COLOR_BLACK);
    // Draw text using the font
    draw_string(10, 10, "Aetherium Hypervisor + VM", COLOR_WHITE, COLOR_BLACK);
    draw_string(10, 30, "Initializing...", COLOR_WHITE, COLOR_BLACK);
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
		
		draw_string(10, 60, "CPU Information:", COLOR_WHITE, COLOR_BLACK);
		draw_string(10, 80, "Vendor: ", COLOR_WHITE, COLOR_BLACK);
		draw_string(200, 80, cpu_info->vendor, COLOR_WHITE, COLOR_BLACK);
		draw_string(10, 100, "Brand: ", COLOR_WHITE, COLOR_BLACK);
		draw_string(200, 100, cpu_info->brand, COLOR_WHITE, COLOR_BLACK);
		draw_string(10, 120, "Features: 0x", COLOR_WHITE, COLOR_BLACK);
		draw_string(200, 120, hex_buffer, COLOR_WHITE, COLOR_BLACK);

	}
	serial_print("Kernel initialization complete. Halting.\n");
	return; // haha, just halt right after this.
}

/*
 * @brief The kernel entry point called by the bootloader.
 * This function is marked with the .text.start section attribute
 * to ensure it is placed at the correct location in the binary for the bootloader to jump to.
 * @param boot_info A pointer to the BootInfo structure provided by the bootloader.
 * @note This function does not return. After calling kernel_main, it enters an infinite loop that halts the CPU.
 */
__attribute__((section(".text.start")))
void kernel_entry(BootInfo *boot_info)
{
    kernel_main(boot_info);

    while (1) {
        halt();
    }
}