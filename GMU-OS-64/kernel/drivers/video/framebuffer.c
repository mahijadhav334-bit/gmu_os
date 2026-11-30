#include <gmu/framebuffer.h>

bool gmu_fb_init(
    gmu_framebuffer_t *fb,
    void *address,
    uint64_t width,
    uint64_t height,
    uint64_t pitch,
    uint16_t bpp
) {
    if (!fb || !address || !width || !height || bpp != 32)
        return false;

    if (pitch < width * 4)
        return false;

    fb->address = (volatile uint32_t *)address;
    fb->width = width;
    fb->height = height;
    fb->pitch = pitch;
    fb->bpp = bpp;
    fb->initialized = true;

    return true;
}

void gmu_fb_put_pixel(
    gmu_framebuffer_t *fb,
    uint64_t x,
    uint64_t y,
    uint32_t color
) {
    if (!fb || !fb->initialized)
        return;

    if (x >= fb->width || y >= fb->height)
        return;

    volatile uint32_t *row =
        (volatile uint32_t *)(
            (uintptr_t)fb->address + y * fb->pitch
        );

    row[x] = color;
}

void gmu_fb_clear(gmu_framebuffer_t *fb, uint32_t color) {
    if (!fb || !fb->initialized)
        return;

    uint64_t color64 = ((uint64_t)color << 32) | color;
    uint64_t pairs = fb->width >> 1;
    bool odd = (fb->width & 1) != 0;

    for (uint64_t y = 0; y < fb->height; y++) {
        volatile uint64_t *row64 =
            (volatile uint64_t *)((uintptr_t)fb->address + y * fb->pitch);

        for (uint64_t x = 0; x < pairs; x++) {
            row64[x] = color64;
        }
        if (odd) {
            volatile uint32_t *row32 = (volatile uint32_t *)row64;
            row32[fb->width - 1] = color;
        }
    }
}
