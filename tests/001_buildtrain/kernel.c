#include <stdint.h>

#define COM1 0x3F8
#define KERNEL_LOAD_ADDR 0x100000

// Boot information structure passed by NABL bootloader
typedef uint16_t CHAR16;
typedef uint64_t UINTN;

typedef struct {
    uint64_t loader_magic;      // Magic value: 0x4E41424C ("NABL")
    uint64_t version;           // Boot protocol version
    CHAR16 *cmdline;            // Kernel command line arguments
    void *system_table;         // UEFI System Table
    void *memory_map;           // Memory map (future)
    void *framebuffer_info;     // Framebuffer info (future)
    void *acpi_table;           // ACPI RSDP (future)
} BootInfo;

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

// Convert wide char to ASCII (simple conversion)
void print_wide_string(CHAR16 *wstr)
{
    if (!wstr) {
        serial_print("<null>");
        return;
    }
    
    while (*wstr) {
        if (*wstr < 128) {
            serial_write((char)*wstr);
        } else {
            serial_write('?');
        }
        wstr++;
    }
}

void kernel_main(BootInfo *boot_info)
{
    serial_init();
    serial_print("=== Test 001: Build Train ===\r\n");
    serial_print("Kernel started at: ");
    print_hex(KERNEL_LOAD_ADDR);
    serial_print("\r\n\r\n");
    
    // Display boot information
    if (boot_info) {
        serial_print("Boot Information:\r\n");
        serial_print("  Loader Magic: ");
        print_hex(boot_info->loader_magic);
        serial_print("\r\n");
        
        serial_print("  Protocol Version: ");
        print_hex(boot_info->version);
        serial_print("\r\n");
        
        serial_print("  System Table: ");
        print_hex((uint64_t)boot_info->system_table);
        serial_print("\r\n");
        
        if (boot_info->cmdline && boot_info->cmdline[0] != 0) {
            serial_print("  Command Line: ");
            print_wide_string(boot_info->cmdline);
            serial_print("\r\n");
        } else {
            serial_print("  Command Line: <none>\r\n");
        }
        
        serial_print("\r\n");
    } else {
        serial_print("Warning: No boot info provided!\r\n\r\n");
    }
    
    serial_print("SUCCESS: Build train test passed!\r\n");
    serial_print("Kernel entry reached successfully.\r\n");
}

/* Place this symbol first in the kernel image so bootloader jump lands here. */
__attribute__((section(".text.start")))
void kernel_entry(BootInfo *boot_info)
{
    kernel_main(boot_info);

    for (;;) {
        __asm__ volatile ("hlt");
    }
}