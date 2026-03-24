#ifndef PS2_H
#define PS2_H

#include <stdint.h>

uint8_t ps2_read_scancode(void);
char ps2_scancode_to_ascii(uint8_t scancode);
void keyboard_type_demo(void);
int find_keyboard(void);

#endif // PS2_H