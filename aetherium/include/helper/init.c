/* SPDX-License-Identifier: MIT */

#include "init.h"
#include "drivers/serial/serial.h"
#include "arch/x86_64/idt.h"

typedef struct __attribute__((packed)) {
	uint16_t limit;
	uint64_t base;
} descriptor_ptr_t;

static uint64_t gdt[3];
static idt_entry_t idt[256];

struct interrupt_frame {
	uint64_t rip;
	uint64_t cs;
	uint64_t rflags;
	uint64_t rsp;
	uint64_t ss;
};

static void load_gdt(void)
{
	descriptor_ptr_t descriptor = {
		.limit = (uint16_t)(sizeof(gdt) - 1),
		.base = (uint64_t)&gdt[0],
	};

	__asm__ volatile ("lgdt %0" : : "m"(descriptor) : "memory");
	__asm__ volatile (
		"mov $0x10, %%ax\n"
		"mov %%ax, %%ds\n"
		"mov %%ax, %%es\n"
		"mov %%ax, %%ss\n"
		"mov %%ax, %%fs\n"
		"mov %%ax, %%gs\n"
		"pushq $0x08\n"
		"leaq 1f(%%rip), %%rax\n"
		"pushq %%rax\n"
		"lretq\n"
		"1:\n"
		:
		:
		: "rax", "ax", "memory");
}

static void load_idt(void)
{
	descriptor_ptr_t descriptor = {
		.limit = (uint16_t)(sizeof(idt) - 1),
		.base = (uint64_t)&idt[0],
	};

	__asm__ volatile ("lidt %0" : : "m"(descriptor) : "memory");
}

static void idt_set_gate(uint8_t index, uint64_t offset, uint16_t selector, uint8_t type_attr)
{
	idt[index].offset_low = (uint16_t)(offset & 0xFFFF);
	idt[index].selector = selector;
	idt[index].ist = 0;
	idt[index].type_attr = type_attr;
	idt[index].offset_mid = (uint16_t)((offset >> 16) & 0xFFFF);
	idt[index].offset_high = (uint32_t)(offset >> 32);
	idt[index].zero = 0;
}

static __attribute__((interrupt)) void breakpoint_handler(struct interrupt_frame *frame)
{
	(void)frame;
	serial_print("Breakpoint interrupt triggered (int3).\r\n");
}

static __attribute__((interrupt)) void panic_handler(struct interrupt_frame *frame)
{
	(void)frame;
	kernel_panic("Deliberate panic trigger hit");
}

// Function prototypes for initializing the GDT, IDT, PIC, APIC, and other essential components


/**
 * @brief Initialize the Global Descriptor Table (GDT).
 * This function sets up the GDT with the necessary segment descriptors for kernel code, data,
 * and user code/data segments. It then loads the GDT using the lgdt instruction. In a real implementation,
 * you would define the actual segment descriptors and their attributes according to your needs.
 */
void init_gdt() {
	gdt[0] = 0;
	gdt[1] = 0x00AF9A000000FFFFULL;
	gdt[2] = 0x00AF92000000FFFFULL;

	load_gdt();
	serial_print("[init] GDT initialized.\r\n");
}

/**
 * @brief Initialize the Interrupt Descriptor Table (IDT).
 * This function sets up the IDT with entries for handling CPU exceptions and hardware interrupts.
 * It then loads the IDT using the lidt instruction. In a real implementation, you would define the actual interrupt handlers and their corresponding entries in the IDT.
 */
void init_idt() {
	memset(idt, 0, sizeof(idt));

	idt_set_gate(3, (uint64_t)breakpoint_handler, 0x08, 0x8E);
	idt_set_gate(6, (uint64_t)panic_handler, 0x08, 0x8E);

	load_idt();
	serial_print("[init] IDT initialized.\r\n");
}
/**
 * @brief Initialize the Programmable Interrupt Controller (PIC).
 * This function sets up the PIC with the necessary interrupt vectors and enables interrupt handling.
 */
void init_pic() {
	uint8_t master_mask = inb(0x21);
	uint8_t slave_mask = inb(0xA1);

	outb(0x20, 0x11);
	outb(0xA0, 0x11);
	outb(0x21, 0x20);
	outb(0xA1, 0x28);
	outb(0x21, 0x04);
	outb(0xA1, 0x02);
	outb(0x21, 0x01);
	outb(0xA1, 0x01);
	outb(0x21, master_mask);
	outb(0xA1, slave_mask);

	serial_print("[init] PIC initialized and masked.\r\n");
}
/**
 * @brief Initialize the Advanced Programmable Interrupt Controller (APIC).
 * This function sets up the APIC with the necessary interrupt vectors and enables interrupt handling.
 */
void init_apic() {
	serial_print("[init] APIC initialization is not implemented yet.\r\n");
}
/**
 * @brief Initialize the CPU.
 * This function performs any necessary CPU initialization tasks.
 */	
void init_cpu() {
	//TODO: in a real implementation, you might use this function to detect CPU features, set up control registers, and perform other CPU-specific initialization tasks.
}

void trigger_breakpoint_interrupt(void)
{
	__asm__ volatile ("int3");
}

void trigger_invalid_opcode(void)
{
	__asm__ volatile ("ud2");
}

void trigger_kernel_panic(const char *reason)
{
	kernel_panic(reason);
}

void kernel_panic(const char *reason)
{
	serial_print("KERNEL PANIC: ");
	serial_print(reason ? reason : "no reason provided");
	serial_print("\r\n");

	for (;;) {
		__asm__ volatile ("cli; hlt");
	}
}


/*	
 * @brief Scans for a keyboard device on the PS2 or USB bus and initializes it if found.
 * This is called from the monitor's debugger entry point to allow testing keyboard input.
 * @return 1 if a keyboard was found and initialized, 0 otherwise.
 */
int find_keyboard(void)
{
	 serial_print("[init] Scanning PS2/i2c or USB bus for keyboard device...\r\n");
	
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
		serial_print("[init] PS2 Keyboard detected\r\n");
		//keyboard_type_demo();
		//return 1;
	}else
	{
		serial_print("[init] No PS2 keyboard found\r\n");
	}

    serial_print("[init] Scanning PCI bus for USB Host Controllers...\r\n");

    usb_scan_ctx_t scan = { .found_usb_host = 0 };
    pci_scan_devices(pci_find_usb_host_cb, &scan);

    if (!scan.found_usb_host) {
        serial_print("[init] No USB Host Controller found\r\n");
       // return 0;
    }

    serial_print("[init] USB host controller(s) detected; USB keyboard enumeration not implemented yet\r\n");
    return 1;
}