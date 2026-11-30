#ifndef GMU_APP_H
#define GMU_APP_H

#include <stdint.h>
#include <stdbool.h>
#include <gmu/framebuffer.h>

typedef enum {
    GMU_APP_FILE_MANAGER = 0,
    GMU_APP_EDITOR,
    GMU_APP_CPUMON,
    GMU_APP_CURSOR,
    GMU_APP_PIANO,
    GMU_APP_SHOOTER,
    GMU_APP_SYSINFO,
    GMU_APP_SHELL,
    GMU_APP_COUNT
} gmu_app_id_t;

typedef struct {
    gmu_app_id_t id;
    const char *name;
    void (*run)(gmu_framebuffer_t *fb);
} gmu_application_t;

void gmu_app_manager_init(void);
bool gmu_app_register(const gmu_application_t *app);
bool gmu_app_launch(gmu_app_id_t id, gmu_framebuffer_t *fb);

#endif
