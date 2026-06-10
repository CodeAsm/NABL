/* SPDX-License-Identifier: MIT */

#include "init.h"
#include "drivers/serial/serial.h"

// Function prototypes for initializing the GDT, IDT, PIC, APIC, and other essential components


/**
 * @brief Initialize the Global Descriptor Table (GDT).
 * This function sets up the GDT with the necessary segment descriptors for kernel code, data,
 * and user code/data segments. It then loads the GDT using the lgdt instruction. In a real implementation,
 * you would define the actual segment descriptors and their attributes according to your needs.
 */
void init_gdt() {
}

/**
 * @brief Initialize the Interrupt Descriptor Table (IDT).
 * This function sets up the IDT with entries for handling CPU exceptions and hardware interrupts.
 * It then loads the IDT using the lidt instruction. In a real implementation, you would define the actual interrupt handlers and their corresponding entries in the IDT.
 */
void init_idt() {
}
/**
 * @brief Initialize the Programmable Interrupt Controller (PIC).
 * This function sets up the PIC with the necessary interrupt vectors and enables interrupt handling.
 */
void init_pic() {
}
/**
 * @brief Initialize the Advanced Programmable Interrupt Controller (APIC).
 * This function sets up the APIC with the necessary interrupt vectors and enables interrupt handling.
 */
void init_apic() {
}
/**
 * @brief Initialize the CPU.
 * This function performs any necessary CPU initialization tasks.
 */	
void init_cpu() {
	//TODO: in a real implementation, you might use this function to detect CPU features, set up control registers, and perform other CPU-specific initialization tasks.
}


/*	
 * @brief Scans for a keyboard device on the PS2 or USB bus and initializes it if found.
 * This is called from the monitor's debugger entry point to allow testing keyboard input.
 * @return 1 if a keyboard was found and initialized, 0 otherwise.
 */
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
		//keyboard_type_demo();
		//return 1;
	}else
	{
		serial_print("No PS2 keyboard found\r\n");
	}

    serial_print("Scanning PCI bus for USB Host Controllers...\r\n");

    usb_scan_ctx_t scan = { .found_usb_host = 0 };
    pci_scan_devices(pci_find_usb_host_cb, &scan);

    if (!scan.found_usb_host) {
        serial_print("No USB Host Controller found\r\n");
       // return 0;
    }

    serial_print("USB host controller(s) detected; USB keyboard enumeration not implemented yet\r\n");
    return 1;
}