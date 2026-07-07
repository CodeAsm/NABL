// SPDX-License-Identifier: MIT
/*
 * pci.c - PCI bus enumeration and access implementation
 *
 * This file contains functions for scanning the PCI bus and accessing PCI configuration space.
 *	
 * Copyright (c) 2026, CodeAsm Nico Vijlbrief
 * Authors: Nico Vijlbrief <nico.vijlbrief@outlook.com>
 * 
 */
#include "pci.h"
#include "../include/util.h"
#include "drivers/serial/serial.h"

/** @brief Read a 32-bit value from PCI configuration space 
 * This function constructs the address for the specified bus, slot, function, and offset, writes it to the PCI configuration address port (0xCF8), and then reads the value from the PCI configuration data port (0xCFC).
 * @param bus The PCI bus number (0-255).
 * @param slot The PCI slot number (0-31).
 * @param func The PCI function number (0-7).
 * @param offset The byte offset within the PCI configuration space (must be aligned to 4 bytes).
 * @return The 32-bit value read from the specified PCI configuration space.
 *
*/
uint32_t pci_read(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset)
{
    uint32_t address = (1U << 31) |          // Enable bit
                       ((uint32_t)bus << 16) |
                       ((uint32_t)slot << 11) |
                       ((uint32_t)func << 8) |
                       (offset & 0xFC);
    
    outl(PCI_CONFIG_ADDRESS, address);
    return inl(PCI_CONFIG_DATA);
}

/** @brief Read BAR0 from a PCI function and return the base address bits. 
 * This function reads the 32-bit value of BAR0 from the PCI configuration space of the specified bus/slot/function, and then masks off the lower 4 bits to get the base address. It also prints the value of BAR0 for debugging purposes.
 * @param bus The PCI bus number.
 * @param slot The PCI slot number.
 * @return The base address from BAR0, with the lower 4 bits masked off.
 *
 * @code{.c}
 * uint8_t bus, slot;
 * if (find_qemu_vga(&bus, &slot)) {
 *     uint32_t bar0 = get_bar0(bus, slot);
 *     print_hex(bar0);
 * }
 * @endcode
*/
uint32_t get_bar0(uint8_t bus, uint8_t slot)
{
    uint32_t bar0 = pci_read(bus, slot, 0, 0x10);
    
    // BAR0 bit 0-3 contain flags; clear them to get base address
    bar0 &= 0xFFFFFFF0;
    
    serial_print("BAR0 (framebuffer base): ");
    print_hex(bar0);
    serial_print("\r\n");
    
    return bar0;
}
//TODO One caveat: your implementation masks with 0xFFFFFFF0, 
//which is correct for memory BARs but not I/O BARs. 
//So if you truly want full generic behavior later, 
//you may also want to mention “memory BAR” in docs or add logic to detect I/O vs memory BAR.


/** @brief Scan the PCI bus and call a callback for each device found. 
 * This function iterates through all possible PCI bus/slot/function combinations, reads the vendor/device ID and class information
 * for each valid device, and calls the provided callback function with a pci_device_t structure representing the device and a context pointer.
 * The callback can return 1 to stop scanning early, or 0 to continue scanning.
 * @param cb The callback function to call for each PCI device found.
 * @param ctx A pointer to a context structure that will be passed to the callback function.
 * @return 1 if the callback signaled to stop scanning, 0 if scanning completed without the callback stopping it.
 *
 */
int pci_scan_devices(pci_scan_callback_t cb, void *ctx)
{
    for (uint16_t bus = 0; bus < 256; bus++) {
        for (uint8_t slot = 0; slot < 32; slot++) {
            uint32_t vd0 = pci_read((uint8_t)bus, slot, 0, 0x00);
            if ((vd0 & 0xFFFF) == 0xFFFF) {
                continue;
            }

            uint32_t header_info = pci_read((uint8_t)bus, slot, 0, 0x0C);
            uint8_t header_type = (header_info >> 16) & 0xFF;
            uint8_t function_count = (header_type & 0x80) ? 8 : 1;

            for (uint8_t func = 0; func < function_count; func++) {
                uint32_t vendor_device = pci_read((uint8_t)bus, slot, func, 0x00);
                uint16_t vendor = vendor_device & 0xFFFF;
#if defined(TEST) 
                if (vendor == 0xFFFF) {
					serial_print("No device at bus ");
					print_hex(bus);
					serial_print(", slot ");
					print_hex(slot);
					serial_print(", function ");
					print_hex(func);
					serial_print("\r\n");
                    continue;
                }
#endif
				serial_print("PCI device found at bus ");
				print_hex(bus);	
				serial_print(", slot ");
				print_hex(slot);
				serial_print(", function ");
				print_hex(func);
				serial_print(" - Vendor ID: ");
				print_hex(vendor);
				serial_print(" Device ID: ");
				print_hex((vendor_device >> 16) & 0xFFFF);
				serial_print("\r\n");
                uint16_t device = (vendor_device >> 16) & 0xFFFF;
                uint32_t class_info = pci_read((uint8_t)bus, slot, func, 0x08);

                pci_device_t dev = {
                    .bus = (uint8_t)bus,
                    .slot = slot,
                    .func = func,
                    .vendor_id = vendor,
                    .device_id = device,
                    .base_class = (class_info >> 24) & 0xFF,
                    .sub_class = (class_info >> 16) & 0xFF,
                    .prog_if = (class_info >> 8) & 0xFF,
                };

                if (cb(&dev, ctx)) {
                    return 1;
                }
            }
        }
    }

    return 0;
}

/** @brief Helper callback to find a specific PCI device by vendor/device ID. 
 * This function checks if the current device matches the target vendor/device ID, and if so, it updates the context with the bus and slot information and signals that the device was found.
 * @param dev Pointer to the PCI device being checked.
 * @param ctx Pointer to a pci_find_ctx_t structure that contains the target vendor/device ID and will be updated if a match is found.
 * @return 1 if the target device is found (to stop scanning), 0 to continue scanning.
 *
*/
int pci_find_device_cb(const pci_device_t *dev, void *ctx)
{
    pci_find_ctx_t *find = (pci_find_ctx_t *)ctx;

    if (dev->vendor_id == find->vendor && dev->device_id == find->device) {
        find->bus = dev->bus;
        find->slot = dev->slot;
        find->found = 1;
        return 1;
    }

    return 0;
}

/** @brief Helper callback to find any USB host controller. 
 * USB Host Controller class code: base=0x0C, sub=0x03
 * This function sets found_usb_host to 1 if a USB host controller is found, and prints its details.
 * 
 * @param dev Pointer to the PCI device being checked.
 * @param ctx Pointer to a usb_scan_ctx_t structure that will be updated if a USB host controller is found.
 * @return 0 to continue scanning, 1 to stop scanning (though in this implementation we always return 0 to find all USB host controllers).
 *
*/
int pci_find_usb_host_cb(const pci_device_t *dev, void *ctx)
{
    usb_scan_ctx_t *scan = (usb_scan_ctx_t *)ctx;

    // USB Host Controller class code: base=0x0C, sub=0x03
    if (dev->base_class == 0x0C && dev->sub_class == 0x03) {
        scan->found_usb_host = 1;

        print_hex(dev->bus);
        serial_write(':');
        print_hex(dev->slot);
        serial_write(':');
        print_hex(dev->func);
        serial_print(" - Vendor ID: ");
        print_hex(dev->vendor_id);
        serial_print(" Device ID: ");
        print_hex(dev->device_id);
        serial_print("\r\n");
    }

    return 0;
}
