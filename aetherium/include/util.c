// SPDX-License-Identifier: MIT
/*
 * util.c - Utility functions for low-level operations
 *
 * This file contains general-purpose utility functions.
 *	
 * Copyright (c) 2026, CodeAsm Nico Vijlbrief
 * Authors: Nico Vijlbrief <nico.vijlbrief@outlook.com>
 * 
 */
#include "util.h"

// I/O port access functions
void outb(uint16_t port, uint8_t value)
{
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

uint8_t inb(uint16_t port)
{
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

void outw(uint16_t port, uint16_t value)
{
	__asm__ volatile ("outw %0, %1" : : "a"(value), "Nd"(port));
}

uint16_t inw(uint16_t port)
{
	uint16_t value;
	__asm__ volatile ("inw %1, %0" : "=a"(value) : "Nd"(port));
	return value;
}

void outl(uint16_t port, uint32_t value)
{
	__asm__ volatile ("outl %0, %1" : : "a"(value), "Nd"(port));
}

uint32_t inl(uint16_t port)
{
	uint32_t value;
	__asm__ volatile ("inl %1, %0" : "=a"(value) : "Nd"(port));
	return value;
}

// Freestanding runtime helper used by compiler-generated calls.
void *memset(void *dst, int value, uint64_t count)
{
    uint8_t *p = (uint8_t *)dst;
    uint8_t v = (uint8_t)value;

    for (uint64_t i = 0; i < count; i++) {
        p[i] = v;
    }

    return dst;
}

void *memcpy(void *dst, const void *src, uint64_t count)
{
	uint8_t *d = (uint8_t *)dst;
	const uint8_t *s = (const uint8_t *)src;

	for (uint64_t i = 0; i < count; i++) {
		d[i] = s[i];
	}

	return dst;
}

/** @brief Halt the CPU by executing the HLT instruction.
 * This function puts the CPU into a halted state until the next external interrupt is received.
 * @note This function does not return and should be used when the system needs to be stopped
 */
void halt()
{
	__asm__ volatile ("hlt");
}