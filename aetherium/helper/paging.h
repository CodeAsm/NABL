/* SPDX-License-Identifier: MIT */
/*
 * paging.h - Basic paging setup for x86_64 kernel
 */
#ifndef PAGING_H
#define PAGING_H

#include <stdint.h>
#include "include/boot_info.h"

// Page table entry flags
#define PAGE_PRESENT        0x001
#define PAGE_WRITABLE       0x002
#define PAGE_USER           0x004
#define PAGE_WRITE_THROUGH  0x008
#define PAGE_CACHE_DISABLE  0x010
#define PAGE_ACCESSED       0x020
#define PAGE_DIRTY          0x040
#define PAGE_SIZE           0x080
#define PAGE_GLOBAL         0x100

// Page table sizes
#define PAGE_SIZE_4K        4096
#define PAGE_TABLE_ENTRIES  512

// Page table structures
typedef uint64_t page_table_entry_t;
typedef page_table_entry_t page_table_t[PAGE_TABLE_ENTRIES];

// Control registers
#define CR0_PG  (1 << 31)  // Enable paging
#define CR4_PAE (1 << 5)   // Physical Address Extension
#define CR4_PGE (1 << 7)   // Page Global Enable

// MSR for EFER
#define MSR_EFER 0xC0000080
#define EFER_LME (1 << 8)  // Long Mode Enable
#define EFER_NXE (1 << 11) // No Execute Enable

// Function declarations
void init_paging(void);
void *alloc_page_table(void);
void map_page(uint64_t virtual_addr, uint64_t physical_addr, uint64_t flags);
void map_framebuffer(FramebufferInfo *fb_info);
void enable_paging(void);

#endif // PAGING_H