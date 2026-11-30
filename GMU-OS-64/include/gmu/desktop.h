#ifndef GMU_DESKTOP_H
#define GMU_DESKTOP_H

#include <gmu/framebuffer.h>

void gmu_desktop_draw(gmu_framebuffer_t *fb);
void gmu_desktop_run(gmu_framebuffer_t *fb);
void gmu_system_restart(gmu_framebuffer_t *fb);
void gmu_system_shutdown(gmu_framebuffer_t *fb);

#endif
