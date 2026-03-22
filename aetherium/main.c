#include <stdint.h>
// Aetherium Hypervisor Kernel - Main Entry Point

typedef uint16_t CHAR16;
typedef uint64_t UINTN;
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

static inline void serial_write_string(const char *str) {
    while (*str) {
        serial_write(*str++);
    }
}

static void serial_write_status(const char *label, int is_present)
{
	UINTN len = 0;
	const UINTN column = 44;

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

int getcpu() 
{
	
	struct {
		uint32_t eax;
		uint32_t ebx;
		uint32_t ecx;
		uint32_t edx;
	} cpu_info;
	__asm__ volatile (
		"cpuid"
		: "=a"(cpu_info.eax), "=b"(cpu_info.ebx), "=c"(cpu_info.ecx), "=d"(cpu_info.edx)
		: "a"(0xB), "c"(0)
	);

	serial_print("CPU Core ID: ");
	uint32_t core_id = cpu_info.ebx & 0xFFFF;
	if (core_id < 10) {
		serial_write('0' + core_id);
	} else {
		serial_write('0' + (core_id / 10));
		serial_write('0' + (core_id % 10));
	}
	serial_write('\n');

	return 0; // Return 0 for now to indicate it's available
}


// Boot information structure passed by NABL bootloader
typedef struct {
    uint64_t loader_magic;      // Magic value: 0x4E41424C ("NABL")
    uint64_t version;           // Boot protocol version
    CHAR16 *cmdline;            // Kernel command line arguments
    void *system_table;         // UEFI System Table
    void *memory_map;           // Memory map (future)
    void *framebuffer_info;     // Framebuffer info (future)
    void *acpi_table;           // ACPI RSDP (future)
} BootInfo;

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
	CHAR16 *cmdline = boot_info->cmdline;
	while (*cmdline) {
		serial_write(*cmdline++);
	}
	serial_write_string("\n");	

	serial_write_string("Boot info summary:\n");
	serial_write_status("Memory map provided by bootloader", boot_info->memory_map != 0);
	serial_write_status("Framebuffer info provided by bootloader", boot_info->framebuffer_info != 0);
	serial_write_status("ACPI table provided by bootloader", boot_info->acpi_table != 0);
	serial_write_status("UEFI System Table available", boot_info->system_table != 0);

	if (getcpu()) {
		serial_write_string("getcpu syscall is available.\n");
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