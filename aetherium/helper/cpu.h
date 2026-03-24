#ifndef CPU_H
#define CPU_H
#include <stdint.h>

typedef struct {
    char vendor[13];
    char brand[49];
    uint32_t features;
} cpu_info_t;

// CPU-specific functions and structures
int getcpu();
cpu_info_t *  detect_cpu_features();
#endif // CPU_H	