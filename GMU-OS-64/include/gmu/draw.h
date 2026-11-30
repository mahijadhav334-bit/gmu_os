#ifndef GMU_DRAW_H
#define GMU_DRAW_H

#include <stdint.h>
#include <gmu/framebuffer.h>

#define GMU_BLACK       0x00000000
#define GMU_WHITE       0x00FFFFFF
#define GMU_BACKGROUND  0x00101827
#define GMU_PANEL       0x001B263B
#define GMU_BLUE        0x003B82F6
#define GMU_CYAN        0x0006B6D4
#define GMU_PURPLE      0x008B5CF6
#define GMU_GREEN       0x0022C55E

void gmu_draw_pixel(gmu_framebuffer_t *fb,
                    uint64_t x, uint64_t y, uint32_t color);

void gmu_draw_rect(gmu_framebuffer_t *fb,
                   uint64_t x, uint64_t y,
                   uint64_t width, uint64_t height,
                   uint32_t color);

void gmu_fill_rect(gmu_framebuffer_t *fb,
                   uint64_t x, uint64_t y,
                   uint64_t width, uint64_t height,
                   uint32_t color);

#endif
