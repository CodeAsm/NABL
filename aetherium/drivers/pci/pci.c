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
#include "../../helper/util.h"
#include "../serial/serial.h"

// PCI Configuration Space Access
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


// Read BAR0 (framebuffer base address)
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


// Enumerate all present PCI functions once; callback can return 1 to stop early.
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
                if (vendor == 0xFFFF) {
                    continue;
                }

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
