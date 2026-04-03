#ifndef ACPI_H
#define ACPI_H
#include "efi.h"

/* ========================================================= */
/* ACPI RSDP                                                */
/* ========================================================= */

typedef struct {
    char signature[8];      // "RSD PTR "
    uint8_t checksum;
    char oem_id[6];
    uint8_t revision;
    uint32_t rsdt_addr;
    uint32_t length;
    uint64_t xsdt_addr;
    uint8_t extended_checksum;
    uint8_t reserved[3];
} ACPI_RSDP;

#endif /* ACPI_H */