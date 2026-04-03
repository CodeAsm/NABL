/* SPDX-License-Identifier: MIT */
/*
 * Header file for the boot info structure: data structures and
 * prototypes of interface functions among boot components.
 */
#ifndef BOOT_INFO_H
#define BOOT_INFO_H

#include <stdint.h>

// Memory map entry for the kernel
typedef struct {
    uint64_t base_addr;
    uint64_t length;
    uint32_t type;     // 1=free, 2=reserved, 3=acpi, 4=nvs, etc.
    uint32_t reserved;
} MemoryMapEntry;

// Framebuffer information
typedef struct {
    uint64_t framebuffer_addr;
    uint32_t width;
    uint32_t height;
    uint32_t pixels_per_scanline;
    uint32_t pixel_format;  // 0=RGB, 1=BGR, 2=BitMask, 3=BLT
    uint32_t red_mask;
    uint32_t green_mask;
    uint32_t blue_mask;
    uint32_t reserved_mask;
} FramebufferInfo;

// Boot information passed from loader to kernel
typedef struct {
    uint64_t loader_magic;      // Magic value: 0x4E41424C ("NABL")
    uint64_t version;           // Boot protocol version
    
    // Essential information
    uint16_t *cmdline;          // Kernel command line arguments
    MemoryMapEntry *memory_map; // Pointer to memory map array
    uint64_t memory_map_count;  // Number of entries in memory map
    FramebufferInfo *framebuffer_info; // Framebuffer details
    void *acpi_rsdp;           // ACPI Root System Description Pointer
    
    // Optional runtime services (NULL if not available)
    void *uefi_system_table;   // UEFI System Table (runtime services only)
} BootInfo;

#endif // BOOT_INFO_H