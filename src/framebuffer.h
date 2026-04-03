#ifndef FRAMEBUFFER_H
#define FRAMEBUFFER_H
#include "efi.h"

/* ========================================================= */
/* Framebuffer Info                                          */
/* ========================================================= */

typedef struct {
    uint64_t framebuffer_addr;
    uint32_t width;
    uint32_t height;
    uint32_t pixels_per_scanline;
    uint32_t pixel_format;  // 0=RGB, 1=BGR, 2=BitMask, 3=BLT
    uint32_t red_mask;
    uint32_t green_mask;
    uint32_t blue_mask;
    uint32_t reserved_mask;
} FramebufferInfo;

#endif /* FRAMEBUFFER_H */