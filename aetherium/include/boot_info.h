/* SPDX-License-Identifier: MIT */
/*
 * Header file for the boot info structure: data structures and
 * prototypes of interface functions among boot components.
 */
#ifndef BOOT_INFO_H
#define BOOT_INFO_H

#include <stdint.h>
#include "helper/util.h"

typedef struct {
    uint64_t loader_magic;      // Magic value: 0x4E41424C ("NABL")
    uint64_t version;           // Boot protocol version
    uint16_t *cmdline;          // Kernel command line arguments
    void *system_table;         // UEFI System Table
    void *memory_map;           // Memory map (future)
    void *framebuffer_info;     // Framebuffer info (future)
    void *acpi_table;           // ACPI RSDP (future)
} BootInfo;

#endif // BOOT_INFO_H