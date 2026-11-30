#ifndef GMU_EDITOR_H
#define GMU_EDITOR_H

#include <stdint.h>
#include <gmu/framebuffer.h>

void gmu_editor_open_node(gmu_framebuffer_t *fb, uint16_t node_id);
void gmu_editor_run(gmu_framebuffer_t *fb);
void gmu_editor_register(void);

#endif
