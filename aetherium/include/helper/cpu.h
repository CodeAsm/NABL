/* SPDX-License-Identifier: MIT */
/*
 * Header file for the CPU helper functions: data structures and
 * prototypes of interface functions among CPU components.
 */
#ifndef CPU_H
#define CPU_H
#include <stdint.h>

/**
 * @brief Structure to hold CPU information
 * This structure contains the CPU vendor string, brand string, and a bitfield for features. 
 * The vendor string is 12 characters plus a null terminator, and the brand string is 48 
 * characters plus a null terminator. The features field is a 32-bit bitfield where each bit
 * represents a specific CPU feature (e.g., APIC, x2APIC, Hypervisor).
 * Example usage:
 * @code{.c}
 * cpu_info_t *cpu_info = getcpu();
 * printf("CPU Vendor: %s\n", cpu_info->vendor);
 * printf("CPU Brand: %s\n", cpu_info->brand);
 * printf("CPU Features: 0x%X\n", cpu_info->features);
 * @endcode
 */
typedef struct {
    char vendor[13];
    char brand[49];
    uint32_t features;
} cpu_info_t;

// CPU-specific functions and structures
cpu_info_t* getcpu();
cpu_info_t *  detect_cpu_features();
#endif // CPU_H	