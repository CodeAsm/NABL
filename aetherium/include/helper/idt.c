/* SPDX-License-Identifier: MIT */
/*
 * Source file for the Interrupt Descriptor Table and functions.
 */
// https://wiki.osdev.org/Interrupt_Service_Routines

#include "idt.h"
#include <stdint.h>
#include <string.h>

idt_entry_t idt[256]; // IDT with 256 entries

// Function to set an interrupt gate in the IDT
void idt_set_gate(uint8_t index, uint64_t offset, uint16_t selector, uint8_t type_attr) {
	idt[index].offset_low = (uint16_t)(offset & 0xFFFF);
	idt[index].selector = selector;
	idt[index].ist = 0; // Interrupt Stack Table offset is not used in x86-64
	idt[index].type_attr = type_attr;
	idt[index].offset_mid = (uint16_t)(offset >> 16);
	idt[index].offset_high = (uint32_t)(offset >> 32);
	idt[index].zero = 0; // Reserved, set to zero
}

// Function to initialize the IDT
void idt_init() {
	// Set up a stub for interrupt handling
	for (int i = 0; i < 256; i++) {
		// Code segment selector is 0x08 (kernel code segment), type_attr is 0x8E for interrupt gate
		idt_set_gate(i, (uint64_t)default_interrupt_handler, 0x08, 0x8E); 
	}
}

// Default interrupt handler stub
void default_interrupt_handler() {
	// This will be overridden by actual handlers in main.c
}
