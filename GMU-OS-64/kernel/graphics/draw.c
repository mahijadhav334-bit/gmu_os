#include <gmu/draw.h>

void gmu_draw_pixel(gmu_framebuffer_t *fb,
                    uint64_t x, uint64_t y, uint32_t color) {
    gmu_fb_put_pixel(fb, x, y, color);
}

void gmu_fill_rect(gmu_framebuffer_t *fb,
                   uint64_t x, uint64_t y,
                   uint64_t width, uint64_t height,
                   uint32_t color) {
    if (!fb || !fb->initialized || !width || !height ||
        x >= fb->width || y >= fb->height)
        return;

    uint64_t max_x = width > fb->width - x ? fb->width : x + width;
    uint64_t max_y = height > fb->height - y ? fb->height : y + height;

    for (uint64_t py = y; py < max_y; py++) {
        volatile uint32_t *row =
            (volatile uint32_t *)((uintptr_t)fb->address + py * fb->pitch);

        for (uint64_t px = x; px < max_x; px++) {
            row[px] = color;
        }
    }
}

void gmu_draw_rect(gmu_framebuffer_t *fb,
                   uint64_t x, uint64_t y,
                   uint64_t width, uint64_t height,
                   uint32_t color) {
    if (!width || !height)
        return;

    gmu_fill_rect(fb, x, y, width, 1, color);
    if (height > 1)
        gmu_fill_rect(fb, x, y + height - 1, width, 1, color);

    gmu_fill_rect(fb, x, y, 1, height, color);
    if (width > 1)
        gmu_fill_rect(fb, x + width - 1, y, 1, height, color);
}
