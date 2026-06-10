/* SPDX-License-Identifier: MIT */
/*
 * Header file for the PCI subsystem: data structures and prototypes for PCI device enumeration
 * and access.
 */
#ifndef PCI_H
#define PCI_H

#include <stdint.h>

// PCI configuration ports
#define PCI_CONFIG_ADDRESS 0xCF8
#define PCI_CONFIG_DATA    0xCFC

typedef struct {
    uint8_t bus;
    uint8_t slot;
    uint8_t func;
    uint16_t vendor_id;
    uint16_t device_id;
    uint8_t base_class;
    uint8_t sub_class;
    uint8_t prog_if;
} pci_device_t;


typedef struct {
    uint16_t vendor;
    uint16_t device;
    uint8_t bus;
    uint8_t slot;
    int found;
} pci_find_ctx_t;


typedef struct {
    int found_usb_host;
} usb_scan_ctx_t;


typedef int (*pci_scan_callback_t)(const pci_device_t *dev, void *ctx);
uint32_t pci_read(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset);
uint32_t get_bar0(uint8_t bus, uint8_t slot);
int pci_scan_devices(pci_scan_callback_t cb, void *ctx);
int pci_find_device_cb(const pci_device_t *dev, void *ctx);
int pci_find_usb_host_cb(const pci_device_t *dev, void *ctx);

#endif // PCI_H