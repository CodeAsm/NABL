/* SPDX-License-Identifier: MIT */
/*
 * Main source file for the graphics helper functions: data structures and
 * prototypes of interface functions among graphics components.
 */

#include "graphics.h"
#include "drivers/pci/video/qemuvga.h"
#include "monitor/monitor.h"
#include "util.h"	

/**
 * @brief Draw a pixel on the screen at (x, y) with the specified color.
 * 
 * @param x	X coordinate of the pixel
 * @param y	Y coordinate of the pixel
 * @param color (ARGB format, graphics.h contains macros that can be used)
 */
void draw_pixel(uint32_t x, uint32_t y, uint32_t color)
{
    if (fb_info->base && x < fb_info->width && y < fb_info->height) {
        uint32_t *pixel = (uint32_t*)((uint8_t*)fb_info->base + y * fb_info->pitch + x * 4);
        *pixel = color;
    }
}

/**
 * @brief Fill the screen with a solid color.
 * 
 * @param color (ARGB format, graphics.h contains macros that can be used)
 */
void fill_screen(uint32_t color)
{
    for (uint32_t y = 0; y < fb_info->height; y++) {
        for (uint32_t x = 0; x < fb_info->width; x++) {
            draw_pixel(x, y, color);
        }
    }
}



/**
 * @brief Draw a rectangle on the screen.
 * 
 * @param x		X coordinate of the top-left corner
 * @param y		Y coordinate of the top-left corner
 * @param width		Width of the rectangle
 * @param height		Height of the rectangle
 * @param color		ARGB format color
 */
void draw_rect(uint32_t x, uint32_t y, uint32_t width, uint32_t height, uint32_t color)
{
    for (uint32_t py = y; py < y + height && py < fb_info->height; py++) {
        for (uint32_t px = x; px < x + width && px < fb_info->width; px++) {
            draw_pixel(px, py, color);
        }
    }
}

/**
 * @brief Draw a character on the screen using the 8x8 font.
 * 
 * @param x			X coordinate of the top-left corner of the character
 * @param y			Y coordinate of the top-left corner of the character
 * @param c			ASCII character to draw
 * @param fg_color	Foreground color (ARGB format)
 * @param bg_color	Background color (ARGB format)
 */
void draw_char(uint32_t x, uint32_t y, char c, uint32_t fg_color, uint32_t bg_color)
{
    const uint32_t scale = 1;

    if (c < 32 || c > 127) {
        c = 32; // Replace non-printable with space
    }
    
    const uint8_t *glyph = font_8x8[c - 32];
    
    for (int row = 0; row < 8; row++) {
        uint8_t bits = glyph[row];
        for (int col = 0; col < 8; col++) {
            uint32_t color = (bits & (1 << col)) ? fg_color : bg_color;

            for (uint32_t dy = 0; dy < scale; dy++) {
                for (uint32_t dx = 0; dx < scale; dx++) {
                    uint32_t pixel_x = x + ((uint32_t)col * scale) + dx;
                    uint32_t pixel_y = y + ((uint32_t)row * scale) + dy;
                    draw_pixel(pixel_x, pixel_y, color);
                }
            }
        }
    }
}

/**
 * @brief Draw a string of text on the screen.
 * 
 * @param x			X coordinate of the top-left corner of the first character
 * @param y			Y coordinate of the top-left corner of the first character
 * @param str		Null-terminated string to draw
 * @param fg_color	Foreground color (ARGB format)
 * @param bg_color	Background color (ARGB format)
 */
void draw_string(uint32_t x, uint32_t y, const char *str, uint32_t fg_color, uint32_t bg_color)
{
    const uint32_t char_w = 8;
    const uint32_t char_h = 8;
    uint32_t cursor_x = x;
    uint32_t cursor_y = y;
    
    while (*str) {
        if (*str == '\n') {
            cursor_x = x;
            cursor_y += char_h;
        } else if (*str == '\r') {
            cursor_x = x;
        } else {
            draw_char(cursor_x, cursor_y, *str, fg_color, bg_color);
            cursor_x += char_w;
            
            // Simple line wrap
            if (cursor_x >= fb_info->width - char_w) {
                cursor_x = x;
                cursor_y += char_h;
            }
        }
        str++;
    }
}
