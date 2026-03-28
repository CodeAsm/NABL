/* SPDX-License-Identifier: MIT */
/*
 * Header file for the CPU helper functions: data structures and
 * prototypes of interface functions among CPU components.
 */
#ifndef CPU_H
#define CPU_H
#include <stdint.h>

typedef struct {
    char vendor[13];
    char brand[49];
    uint32_t features;
} cpu_info_t;

// CPU-specific functions and structures
cpu_info_t* getcpu();
cpu_info_t *  detect_cpu_features();
#endif // CPU_H	