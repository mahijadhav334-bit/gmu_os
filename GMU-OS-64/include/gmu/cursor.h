#ifndef GMU_CURSOR_H
#define GMU_CURSOR_H

#include <stdint.h>
#include <gmu/framebuffer.h>

typedef enum {
    GMU_CURSOR_STYLE_ARROW = 0,
    GMU_CURSOR_STYLE_SOLID_BLOCK,
    GMU_CURSOR_STYLE_HALF_BLOCK,
    GMU_CURSOR_STYLE_CROSSHAIR,
    GMU_CURSOR_STYLE_HIDDEN,
    GMU_CURSOR_STYLE_COUNT
} gmu_cursor_style_t;

extern gmu_cursor_style_t g_current_cursor_style;

void gmu_cursor_set_style(gmu_cursor_style_t style);
gmu_cursor_style_t gmu_cursor_get_style(void);
void gmu_cursor_render(gmu_framebuffer_t *fb, int32_t x, int32_t y);

void gmu_cursor_hide(gmu_framebuffer_t *fb);
void gmu_cursor_show(gmu_framebuffer_t *fb, int32_t x, int32_t y);

void gmu_cursor_options_run(gmu_framebuffer_t *fb);
void gmu_cursor_options_register(void);

#endif
