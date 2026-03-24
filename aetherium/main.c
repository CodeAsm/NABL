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

/*
void serial_init()
{
    outb(0x3F8 + 1, 0x00);
}

void serial_write(char c)
{
    while ((inb(0x3F8 + 5) & 0x20) == 0);
    outb(0x3F8, c);
}

void serial_print(const char* str)
{
    while (*str)
        serial_write(*str++);
}

*/
static inline void serial_write_string(const char *str) {
    while (*str) {
        serial_write(*str++);
    }
}

static void serial_write_status(const char *label, int is_present)
{
	int len = 0;
	const int column = 44;

	serial_write_string(label);

	while (label[len]) {
		len++;
	}

	while (len < column) {
		serial_write(' ');
		len++;
	}

	if (is_present) {
		serial_write_string("\033[32m[ yes ]\033[0m\n");
	} else {
		serial_write_string("\033[31m[ no  ]\033[0m\n");
	}
}


void kernel_main( BootInfo *boot_info)
{
    serial_init();
	// Validate boot magic
	if (boot_info->loader_magic != 0x4E41424C) { // "NABL" in little-endian
		serial_write_string("Invalid bootloader magic! Expected 'NABL'.\n");
		return;
	}
	
	if (boot_info->system_table == 0) {
		serial_write_string("UEFI System Table pointer is null!\n");
		return;
	}

	if (boot_info->cmdline == 0) {
		serial_write_string("Kernel command line pointer is null!\n");
		return;
	}

	// Check protocol version
	if (boot_info->version < 1) {
		serial_write_string("Invalid bootloader version! Expected at least 1.\n");
		return;
	}
	serial_write_string("Bootloader magic and version validated successfully.\n");

	// Print kernel command line
	serial_write_string("Kernel command line: ");
	uint16_t *cmdline = boot_info->cmdline;
	while (*cmdline) {
		serial_write(*cmdline++);
	}
	serial_write_string("\n");	

	serial_write_string("Boot info summary:\n");
	serial_write_status("Memory map provided by bootloader", boot_info->memory_map != 0);
	if (boot_info->framebuffer_info) {
		serial_write_string("Framebuffer info provided by bootloader:\n");
		framebuffer_info_t *fb = (framebuffer_info_t *)boot_info->framebuffer_info;
		serial_write_string("  Resolution: ");
		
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

	if (getcpu()) {
		serial_write_string("getcpu syscall is available.\n");
	}

	//TODO Ugly direct draw... need specific libs for this
    fill_screen(COLOR_BLACK);
    // Draw text using the font
    draw_string(10, 10, "Aetherium Hypervisor + VM", COLOR_WHITE, COLOR_BLACK);
    draw_string(10, 30, "Initializing...", COLOR_WHITE, COLOR_BLACK);

	cpu_info_t *cpu_info = detect_cpu_features();
	if (cpu_info) {
		serial_write_string("CPU information retrieved successfully.\n");
		serial_write_string("CPU Vendor: ");
		serial_write_string(cpu_info->vendor);
		serial_write_string("\nCPU Brand: ");
		serial_write_string(cpu_info->brand);
		serial_write_string("\nCPU Features: 0x");
		char hex_buffer[9];
		for (int i = 0; i < 8; i++) {
			hex_buffer[i] = "0123456789ABCDEF"[(cpu_info->features >> (28 - i * 4)) & 0xF];
		}
		hex_buffer[8] = '\0';
		serial_write_string(hex_buffer);
		serial_write_string("\n");
		
		draw_string(10, 60, "CPU Information:", COLOR_WHITE, COLOR_BLACK);
		draw_string(10, 80, "Vendor: ", COLOR_WHITE, COLOR_BLACK);
		draw_string(80, 80, cpu_info->vendor, COLOR_WHITE, COLOR_BLACK);
		draw_string(10, 100, "Brand: ", COLOR_WHITE, COLOR_BLACK);
		draw_string(80, 100, cpu_info->brand, COLOR_WHITE, COLOR_BLACK);
		draw_string(10, 120, "Features: ", COLOR_WHITE, COLOR_BLACK);
		draw_string(100, 120, hex_buffer, COLOR_WHITE, COLOR_BLACK);	

	}
	serial_write_string("Kernel initialization complete. Halting.\n");
	while (1) {
		__asm__ volatile ("hlt");		
}

}

/*
	 * Kernel entry point called by the bootloader.
	 * This function is placed in a special section to ensure it's at the correct address.
*/
__attribute__((section(".text.start")))
void kernel_entry(BootInfo *boot_info)
{
    kernel_main(boot_info);

    for (;;) {
        __asm__ volatile ("hlt");
    }
}