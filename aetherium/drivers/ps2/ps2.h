/* SPDX-License-Identifier: MIT */
/*
 * Header file for the PS2 driver: data structures and
 * prototypes of interface functions among PS2 components.
 */
#ifndef PS2_H
#define PS2_H

#include <stdint.h>

uint8_t ps2_read_scancode(void);
char ps2_scancode_to_ascii(uint8_t scancode);
void keyboard_type_demo(void);
int find_keyboard(void);

#endif // PS2_H