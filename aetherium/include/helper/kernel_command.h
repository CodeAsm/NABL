/* SPDX-License-Identifier: MIT */
/*
 * Header file for the kernel command line structure
 */
#ifndef KERNEL_COMMANDLINE_H
#define KERNEL_COMMANDLINE_H

#include <stdint.h>
#include <string.h>

typedef struct {
    char *cmd; // Null-terminated UTF-16 string containing the kernel command line
	char *value; // Null-terminated UTF-16 string containing the value of the command line argument (if applicable)
} kernelcommandline_value_t;




#endif // KERNEL_COMMANDLINE_H