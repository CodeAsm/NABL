/* SPDX-License-Identifier: MIT */
/*
 * Header file for the UTIL helper functions: data structures and
 * prototypes of interface functions among UTIL components.
 */
#ifndef UTIL_H
#define UTIL_H
#include <stdint.h>

// I/O port access functions
void outb(uint16_t port, uint8_t value);
uint8_t inb(uint16_t port);
void outw(uint16_t port, uint16_t value);
uint16_t inw(uint16_t port);
void outl(uint16_t port, uint32_t value);
uint32_t inl(uint16_t port);

// Freestanding runtime helper used by compiler-generated calls.
void *memset(void *dst, int value, uint64_t count);
void *memcpy(void *dst, const void *src, uint64_t count);

void halt(void);

// Framebuffer info passed from bootloader
typedef struct {
    uint32_t *base;
    uint32_t width;
    uint32_t height;
    uint32_t pitch;
} framebuffer_info_t;

#endif // UTIL_H