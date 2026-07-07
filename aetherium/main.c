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
#include "include/helper/paging.h"

framebuffer_info_t *fb_info = 0; // Will be set from BootInfo

// Aetherium Hypervisor Kernel - Main Entry Point

//TODO: init and idt

//- Fase 0: Fundament (boot + kernel readiness)
// Long mode kernel stabiel krijgen (paging, IDT, GDT)
// ^^ done? done, now below
// Memory manager (page allocator + phys/virt mapping)
// Basis interrupt handling (exceptions + IRQ routing)
// Timer (APIC of PIT, maakt niet uit voor nu)
// Debug output (serial of framebuffer)


/*
 * @brief The initialization function for the Aetherium Hypervisor kernel.
 * @param boot_info A pointer to the BootInfo structure provided by the bootloader.
 */
void kernel_init( BootInfo *boot_info)
{    
	serial_init();
    serial_print("Kernel_main entered\n");

	// Validate boot magic
	if (boot_info->loader_magic != 0x4E41424C) { // "NABL" in little-endian
		serial_print("Invalid bootloader magic! Expected 'NABL'.\n");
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
    
	/// Initialize basic paging
	init_paging();
    
	// Map framebuffer if available
	if (boot_info->framebuffer_info) {
		map_framebuffer((FramebufferInfo *)boot_info->framebuffer_info);
	}
	enable_paging();
	//printf("Paging initialized and enabled.\n");
	// init (GDT, IDT, PIC/APIC, etc.) TODO
	init_gdt();
	init_idt();
	init_pic();
	init_apic();

	serial_print("Bootloader magic and version validated successfully.\n");
    
    // Set framebuffer info from BootInfo
    if (boot_info->framebuffer_info) {
        fb_info = (framebuffer_info_t *)boot_info->framebuffer_info;
    }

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
	serial_write_status("ACPI RSDP provided by bootloader", boot_info->acpi_rsdp != 0);
	serial_write_status("Memory map provided by bootloader", boot_info->memory_map != 0 && boot_info->memory_map_count > 0);
	serial_write_status("UEFI System Table available", boot_info->uefi_system_table != 0);

	// Print memory map info if available
	if (boot_info->memory_map && boot_info->memory_map_count > 0) {
		serial_print("Memory map contains ");
		// Simple number printing for count
		uint64_t count = boot_info->memory_map_count;
		if (count >= 100) serial_write('0' + count / 100);
		if (count >= 10) serial_write('0' + (count / 10) % 10);
		serial_write('0' + count % 10);
		serial_print(" entries\n");
	}

	return;

}

/*
 * @brief The main entry point for the Aetherium Hypervisor kernel.
 * @param boot_info A pointer to the BootInfo structure provided by the bootloader.
 */
void kernel_main( BootInfo *boot_info)
{


	//TODO: enter debug
	monitor_init();
	monitor_enter_debugger();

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
	kernel_init(boot_info);
    kernel_main(boot_info);

    while (1) {
        halt();
    }
}