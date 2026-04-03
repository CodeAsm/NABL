/* SPDX-License-Identifier: MIT */
/*
 * paging.c - Basic paging setup for x86_64 kernel
 */

#include "paging.h"
#include <stdint.h>

// Page tables (statically allocated for now)
static page_table_t pml4_table __attribute__((aligned(PAGE_SIZE_4K)));
static page_table_t pdp_table __attribute__((aligned(PAGE_SIZE_4K)));
static page_table_t pd_tables[4] __attribute__((aligned(PAGE_SIZE_4K))); // 4 PD tables for 4GB
static page_table_t pt_tables[4][512] __attribute__((aligned(PAGE_SIZE_4K))); // PT tables

// Simple page allocator (just increments a pointer for now)
static uint64_t next_free_page = 0x100000; // Start after 1MB

void *alloc_page_table(void) {
    void *page = (void *)next_free_page;
    next_free_page += PAGE_SIZE_4K;
    return page;
}

void map_page(uint64_t virtual_addr, uint64_t physical_addr, uint64_t flags) {
    // Calculate indices
    uint64_t pml4_index = (virtual_addr >> 39) & 0x1FF;
    uint64_t pdp_index = (virtual_addr >> 30) & 0x1FF;
    uint64_t pd_index = (virtual_addr >> 21) & 0x1FF;
    uint64_t pt_index = (virtual_addr >> 12) & 0x1FF;
	// Set up page tables if not already present
    // Ensure PML4 -> PDP
    if (!(pml4_table[pml4_index] & PAGE_PRESENT)) {
        pml4_table[pml4_index] = ((uint64_t)&pdp_table) | PAGE_PRESENT | PAGE_WRITABLE;
    }

    // Ensure PDP -> PD
    if (!(pdp_table[pdp_index] & PAGE_PRESENT)) {
        pdp_table[pdp_index] = ((uint64_t)&pd_tables[pdp_index]) | PAGE_PRESENT | PAGE_WRITABLE;
    }

    // Ensure PD -> PT
    if (!(pd_tables[pdp_index][pd_index] & PAGE_PRESENT)) {
        pd_tables[pdp_index][pd_index] = ((uint64_t)&pt_tables[pdp_index][pd_index]) | PAGE_PRESENT | PAGE_WRITABLE;
    }

    // Set PT entry
    pt_tables[pdp_index][pd_index][pt_index] = (physical_addr & ~0xFFF) | (flags & 0xFFF) | PAGE_PRESENT;
}

void init_paging(void) {
    // Clear all page tables
    for (int i = 0; i < PAGE_TABLE_ENTRIES; i++) {
        pml4_table[i] = 0;
        pdp_table[i] = 0;
        for (int j = 0; j < 4; j++) {
            pd_tables[j][i] = 0;
            for (int k = 0; k < PAGE_TABLE_ENTRIES; k++) {
                pt_tables[j][i][k] = 0;
            }
        }
    }

    // Set up PML4 -> PDP mapping for first loaded area
    pml4_table[0] = ((uint64_t)&pdp_table) | PAGE_PRESENT | PAGE_WRITABLE;

    // Set up PDP -> PD mappings (each PD covers 1GB)
    for (int i = 0; i < 4; i++) {
        pdp_table[i] = ((uint64_t)&pd_tables[i]) | PAGE_PRESENT | PAGE_WRITABLE;

        // For each PD entry, link to PT table
        for (int j = 0; j < PAGE_TABLE_ENTRIES; j++) {
            pd_tables[i][j] = ((uint64_t)&pt_tables[i][j]) | PAGE_PRESENT | PAGE_WRITABLE;

            // Identity map first 2MB per PT table (wrapped into 4GB identity for now)
            uint64_t base_addr = ((uint64_t)i << 30) + ((uint64_t)j << 21);
            for (int k = 0; k < PAGE_TABLE_ENTRIES; k++) {
                uint64_t phys = base_addr + ((uint64_t)k << 12);
                pt_tables[i][j][k] = phys | PAGE_PRESENT | PAGE_WRITABLE;
            }
        }
    }
}

void enable_paging(void) {
    // Load CR3 with PML4 base
    __asm__ volatile("mov %0, %%cr3" : : "r"((uint64_t)&pml4_table));

    // Enable PAE
    uint64_t cr4;
    __asm__ volatile("mov %%cr4, %0" : "=r"(cr4));
    cr4 |= CR4_PAE;
    __asm__ volatile("mov %0, %%cr4" : : "r"(cr4));

    // Enable long mode in EFER
    uint64_t efer;
    uint32_t edx, eax;
    __asm__ volatile("rdmsr" : "=d"(edx), "=a"(eax) : "c"(MSR_EFER));
    efer = ((uint64_t)edx << 32) | eax;
    efer |= EFER_LME | EFER_NXE;
    edx = (uint32_t)(efer >> 32);
    eax = (uint32_t)efer;
    __asm__ volatile("wrmsr" : : "c"(MSR_EFER), "d"(edx), "a"(eax));

    // Enable paging
    uint64_t cr0;
    __asm__ volatile("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= CR0_PG;
    __asm__ volatile("mov %0, %%cr0" : : "r"(cr0));
}

void map_framebuffer(FramebufferInfo *fb_info) {
    if (!fb_info) return;

    uint64_t fb_addr = fb_info->framebuffer_addr;
    uint64_t fb_size = (uint64_t)fb_info->width * fb_info->height * 4; // 32-bit pixels
    uint64_t num_pages = (fb_size + PAGE_SIZE_4K - 1) / PAGE_SIZE_4K;

    for (uint64_t i = 0; i < num_pages; i++) {
        uint64_t virt_addr = fb_addr + i * PAGE_SIZE_4K;
        uint64_t phys_addr = fb_addr + i * PAGE_SIZE_4K;
        map_page(virt_addr, phys_addr, PAGE_WRITABLE);
    }
}