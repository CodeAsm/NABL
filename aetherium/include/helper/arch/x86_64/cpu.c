// SPDX-License-Identifier: MIT
/*
 * cpu.c - CPU-specific functions and structures
 *
 * This file contains functions for retrieving CPU information and detecting features.
 *	
 * Copyright (c) 2026, CodeAsm Nico Vijlbrief
 * Authors: Nico Vijlbrief <nico.vijlbrief@outlook.com>
 * 
 */
#include "cpu.h"
#include "util.h"
#include "../../../../drivers/serial/serial.h"

//TODO, features detectie structure is weird, why and determine maybe substructure.
/** @brief Retrieve CPU information and features.
 * This function uses the CPUID instruction to get the CPU vendor string, brand string, and feature bits. It fills a cpu_info_t structure with this information and returns a pointer to it.
 * @return A pointer to a cpu_info_t structure containing the CPU information and features.
 *
 * @code{.c}
 * cpu_info_t *cpu_info = getcpu();
 * printf("CPU Vendor: %s\n", cpu_info->vendor);
 * printf("CPU Brand: %s\n", cpu_info->brand);
 * printf("CPU Features: 0x%X\n", cpu_info->features);
 * @endcode
*/
cpu_info_t* getcpu() 
{
	struct {
		uint32_t eax;
		uint32_t ebx;
		uint32_t ecx;
		uint32_t edx;
	} cpu_info;
	
	cpu_info_t *cpu_info_ptr = (cpu_info_t*)0x120000; // Place CPU info at a known address
	
	// Get vendor string (CPUID leaf 0)
	__asm__ volatile (
		"cpuid"
		: "=a"(cpu_info.eax), "=b"(cpu_info.ebx), "=c"(cpu_info.ecx), "=d"(cpu_info.edx)
		: "a"(0)
	);
	
	char vendor[13] = {0};
	vendor[0] = (cpu_info.ebx) & 0xFF;
	vendor[1] = (cpu_info.ebx >> 8) & 0xFF;
	vendor[2] = (cpu_info.ebx >> 16) & 0xFF;
	vendor[3] = (cpu_info.ebx >> 24) & 0xFF;
	vendor[4] = (cpu_info.edx) & 0xFF;
	vendor[5] = (cpu_info.edx >> 8) & 0xFF;
	vendor[6] = (cpu_info.edx >> 16) & 0xFF;
	vendor[7] = (cpu_info.edx >> 24) & 0xFF;
	vendor[8] = (cpu_info.ecx) & 0xFF;
	vendor[9] = (cpu_info.ecx >> 8) & 0xFF;
	vendor[10] = (cpu_info.ecx >> 16) & 0xFF;
	vendor[11] = (cpu_info.ecx >> 24) & 0xFF;
	vendor[12] = '\0';
	
	// Copy vendor to struct
	for (int i = 0; i < 13; i++) {
		cpu_info_ptr->vendor[i] = vendor[i];
	}
	
	serial_print("CPU Vendor: ");
	serial_print(vendor);
	serial_write('\n');
	
	// Get brand string (CPUID leaves 0x80000002, 0x80000003, 0x80000004)
	char brand[49] = {0};
	int idx = 0;
	
	for (uint32_t leaf = 0x80000002; leaf <= 0x80000004 && idx < 48; leaf++) {
		__asm__ volatile (
			"cpuid"
			: "=a"(cpu_info.eax), "=b"(cpu_info.ebx), "=c"(cpu_info.ecx), "=d"(cpu_info.edx)
			: "a"(leaf)
		);
		
		// Each register holds 4 bytes
		for (int i = 0; i < 4 && idx < 48; i++) {
			brand[idx++] = (cpu_info.eax >> (i * 8)) & 0xFF;
		}
		for (int i = 0; i < 4 && idx < 48; i++) {
			brand[idx++] = (cpu_info.ebx >> (i * 8)) & 0xFF;
		}
		for (int i = 0; i < 4 && idx < 48; i++) {
			brand[idx++] = (cpu_info.ecx >> (i * 8)) & 0xFF;
		}
		for (int i = 0; i < 4 && idx < 48; i++) {
			brand[idx++] = (cpu_info.edx >> (i * 8)) & 0xFF;
		}
	}
	brand[48] = '\0';
	
	// Copy brand to struct
	for (int i = 0; i < 49; i++) {
		cpu_info_ptr->brand[i] = brand[i];
	}
	
	serial_print("CPU Brand: ");
	serial_print(brand);
	serial_write('\n');
	
	cpu_info_ptr->features = 0; // Initialize the features field

	// TODO: Detect features using CPUID leaf 1 and 7, and set bits in cpu_info_ptr->features accordingly.

	// Get vendor string (CPUID leaf 1 and 7 for features)
	__asm__ volatile (
		"cpuid"
		: "=a"(cpu_info.eax), "=b"(cpu_info.ebx), "=c"(cpu_info.ecx), "=d"(cpu_info.edx)
		: "a"(1)	// Processor Info and Feature Bits
	);

	cpu_info_ptr->features = 0;
	// Example: Check for APIC (bit 9 of EBX in leaf 1)
	if (cpu_info.ebx & (1 << 9)) {
		cpu_info_ptr->features |= (1 << 0); // Set bit 0 for APIC
	}
	// Check for x2APIC (bit 21 of EBX in leaf 1)
	if (cpu_info.ebx & (1 << 21)) {
		cpu_info_ptr->features |= (1 << 1); // Set bit 1 for x2APIC
	}
	// Check for Hypervisor (bit 31 of ECX in leaf 1)
	if (cpu_info.ecx & (1 << 31)) {
		cpu_info_ptr->features |= (1 << 2); // Set bit 2 for Hypervisor
	}	
	
	__asm__ volatile (
		"cpuid"
		: "=a"(cpu_info.eax), "=b"(cpu_info.ebx), "=c"(cpu_info.ecx), "=d"(cpu_info.edx)
		: "a"(7), "c"(0) // Extended Features
	);
	// Check for SGX (bit 2 of EBX in leaf 7)
	if (cpu_info.ebx & (1 << 2)) {
		cpu_info_ptr->features |= (1 << 3); // Set bit 3
	}
	// Check for VMX (bit 5 of ECX in leaf 1)
	if (cpu_info.ecx & (1 << 5)) {
		cpu_info_ptr->features |= (1 << 4); // Set bit 4
	}	
	
	return cpu_info_ptr;
}

//TODO either seperate or combine with getcpu 
/** @brief Detect CPU features and fill a cpu_info_t structure.
 * This function is a placeholder for more detailed feature detection logic. It currently fills the cpu_info_t structure with dummy vendor and brand strings, and initializes the features field to 0. In a real implementation, you would use CPUID to detect specific features and set the corresponding bits in the features field.
 * @return A pointer to a cpu_info_t structure containing the detected CPU information and features.
 *
*/
cpu_info_t * detect_cpu_features() {
	struct {
		uint32_t eax;
		uint32_t ebx;
		uint32_t ecx;
		uint32_t edx;
	} cpu_info;

	__asm__ volatile (
		"cpuid"
		: "=a"(cpu_info.eax), "=b"(cpu_info.ebx), "=c"(cpu_info.ecx), "=d"(cpu_info.edx)
		: "a"(0x1) // Request processor info and feature bits
	);

	__asm__ volatile (
		"cpuid"
		: "=a"(cpu_info.eax), "=b"(cpu_info.ebx), "=c"(cpu_info.ecx), "=d"(cpu_info.edx)
		: "a"(0x7), "c"(0) // Request extended features
	);
	/*
	int has_apic = (cpu_info.ebx & (1 << 9)) != 0;
	int has_x2apic = (cpu_info.ebx & (1 << 21)) != 0;
	int has_hypervisor = (cpu_info.ecx & (1 << 31)) != 0;
	*/


	// Global Descriptor Table
	// Local Descriptor Table
	// Interrupt Descriptor Table


	// CPU的工作模式 (protected mode, long mode)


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

	cpu_info_t *info = (cpu_info_t*)0x120000; // Place CPU info at a known address
	// For simplicity, we'll just fill in the vendor and brand strings with dummy data
	// In a real implementation, you'd use CPUID to get the actual vendor and brand
	// For example, you can use CPUID with EAX=0 to get the vendor string, and EAX=0x80000002 to 0x80000004 to get the brand string
	// #define CPU_FEATURE_APIC (1 << 0)
	// #define CPU_FEATURE_X2APIC (1 << 1)
	// #define CPU_FEATURE_HYPERVISOR (1 << 2)
	// Dummy values for demonstration

	cpu_info_t *cpu_info_ptr = (cpu_info_t*)0x120000; // Place CPU info at a known address
	// Fill in the vendor string (12 characters + null terminator)
	const char *vendor_str = "GenuineIntel"; // Example vendor string
	for (int i = 0; i < 12; i++) {
		cpu_info_ptr->vendor[i] = vendor_str[i];
	}
	cpu_info_ptr->vendor[12] = '\0'; // Null terminate the vendor string

	// Fill in the brand string (48 characters + null terminator)
	const char *brand_str = "Intel(R) Core(TM) i42-1337K CPU @ 3.141GHz"; // Example brand string
	for (int i = 0; i < 48; i++) {
		cpu_info_ptr->brand[i] = brand_str[i];
	}
	cpu_info_ptr->brand[48] = '\0'; // Null terminate the brand string
	cpu_info_ptr->features = 0; // Initialize the features field


	return cpu_info_ptr;
}