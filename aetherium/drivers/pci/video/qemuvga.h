/* SPDX-License-Identifier: MIT */
/*
 * Header file for the QEMU VGA driver: data structures and
 * prototypes of interface functions among QEMU VGA components.
 */

#ifndef QEMU_VGA_H
#define QEMU_VGA_H

#include <stdint.h>
#include "helper/util.h"
#include "helper/graphics/graphics.h"
#include "drivers/pci/pci.h"
#include "drivers/serial/serial.h"

// QEMU VGA specific constants
#define QEMU_VGA_VENDOR 0x1234
#define QEMU_VGA_DEVICE 0x1111

// VBE registers
#define VBE_DISPI_IOPORT_INDEX 0x01CE
#define VBE_DISPI_IOPORT_DATA 0x01CF

// VBE modes
#define VBE_DISPI_DISABLED 0x00
#define VBE_DISPI_ENABLED 0x01
#define VBE_DISPI_LFB_ENABLED 0x02

// VBE register indexes
#define VBE_DISPI_INDEX_XRES   0x01
#define VBE_DISPI_INDEX_YRES   0x02
#define VBE_DISPI_INDEX_BPP    0x03
#define VBE_DISPI_INDEX_ENABLE 0x04

// Defined in photon.c; used by drawing helpers in qemuvga.c
extern framebuffer_info_t *fb_info;

// Function prototypes
int find_qemu_vga(uint8_t *bus_out, uint8_t *slot_out);
void vbe_write(uint16_t index, uint16_t value);
uint16_t vbe_read(uint16_t index);
void bochs_set_mode(uint16_t width, uint16_t height, uint16_t bpp);
int init_qemu_video(framebuffer_info_t *fb);
void draw_pixel(uint32_t x, uint32_t y, uint32_t color);
void fill_screen(uint32_t color);
void draw_rect(uint32_t x, uint32_t y, uint32_t width, uint32_t height, uint32_t color);
void draw_char(uint32_t x, uint32_t y, char c, uint32_t fg_color, uint32_t bg_color);
void draw_string(uint32_t x, uint32_t y, const char *str, uint32_t fg_color, uint32_t bg_color);

#endif // QEMU_VGA_H