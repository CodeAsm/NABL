/* SPDX-License-Identifier: MIT */
/* Helper routines for drawing images using draw_pixel */

#ifndef AETHERIUM_HELPER_GRAPHICS_IMAGE_H
#define AETHERIUM_HELPER_GRAPHICS_IMAGE_H

#include <stdint.h>
#include "graphics.h"

/*
 * Gebruik draw_pixel om een afbeelding te tekenen op een gegeven positie.
 * pixels: pointer naar width*height ARGB (uint32_t) pixels, row-major.
 */
static inline void draw_image(uint32_t x, uint32_t y, uint32_t width, uint32_t height, const uint32_t *pixels)
{
    if (!pixels) return;

    for (uint32_t row = 0; row < height; row++) {
        for (uint32_t col = 0; col < width; col++) {
            uint32_t color = pixels[row * width + col];
            /* gebruik de bestaande draw_pixel functie */
            draw_pixel(x + col, y + row, color);
        }
    }
}


#endif /* AETHERIUM_HELPER_GRAPHICS_IMAGE_H */
