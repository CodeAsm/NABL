/* SPDX-License-Identifier: MIT */
/*
 * Header file for the Interrupt Descriptor Table and functions.
 */
#ifndef IDT_H
#define IDT_H

#include <stdint.h>
// 即中断描述符表，和GDT类似 (IDT)

	// 中断描述符结构 (Interrupt Descriptor Table Entry)
	/*
	typedef struct {
		uint16_t offset_low;   // Offset bits 0..15	
		uint16_t selector;     // Code segment selector in GDT or LDT
		uint8_t ist;          // Interrupt Stack Table offset (0-7)
		uint8_t type_attr;    // Type and attributes
		uint16_t offset_mid;   // Offset bits 16..31
		uint32_t offset_high;  // Offset bits 32..63
		uint32_t zero;        // Reserved, set to zero
	} __attribute__((packed)) idt_entry_t;
	*/
//TODO: 2 - Add function prototypes for initializing the IDT and setting up interrupt handlers.
// IDT entry structure
typedef struct {
	uint16_t offset_low;    // Lower 16 bits of handler function address, offset bits 0..15
	uint16_t selector;      // Code segment selector in GDT or LDT
	uint8_t  ist;           // Interrupt Stack Table offset (0 if not used - 0-7)
	uint8_t  type_attr;     // Type and attributes
	uint16_t offset_mid;    // Offset bits 16..31 Middle 16 bits of handler function address
	uint32_t offset_high;   // Offset bits 32..63 Higher 32 bits of handler function address
	uint32_t zero;          // Reserved, set to zero
} __attribute__((packed)) idt_entry_t;

void default_interrupt_handler() ; // Default interrupt handler stub
#endif // IDT_H