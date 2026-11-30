#ifndef GMU_FONT_H
#define GMU_FONT_H

#include <stdint.h>
#include <gmu/framebuffer.h>

void gmu_draw_char(
    gmu_framebuffer_t *fb,
    uint64_t x,
    uint64_t y,
    char c,
    uint32_t fg,
    uint32_t bg
);

void gmu_draw_text(
    gmu_framebuffer_t *fb,
    uint64_t x,
    uint64_t y,
    const char *text,
    uint32_t fg,
    uint32_t bg
);

#endif
