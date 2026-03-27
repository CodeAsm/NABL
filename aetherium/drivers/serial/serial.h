/* SPDX-License-Identifier: MIT */
/*
 * Header file for the serial driver: data structures and
 * prototypes of interface functions among serial components.
 */
#ifndef SERIAL_H
#define SERIAL_H
#include <stdint.h>
#include "../../helper/util.h"


#define COM1 0x3F8
#define COM2 0x2F8
#define COM3 0x3E8
#define COM4 0x2E8

void serial_init(void);
void serial_write(char c);
void serial_print(const char* str);
void serial_write_string(const char *str);
void serial_write_status(const char *label, int is_present);
void print_hex(uint64_t value);
void print_wide_string(uint16_t *wstr);

#endif // SERIAL_H