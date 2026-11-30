#include <stdint.h>
#include <stdbool.h>
#include <gmu/mouse.h>
#include <gmu/ps2.h>

#define PS2_DATA    0x60
#define PS2_COMMAND 0x64
#define PS2_STATUS  0x64
#define STATUS_OUTPUT_FULL 0x01
#define STATUS_INPUT_FULL  0x02

static uint8_t packet[3];
static uint8_t packet_index = 0;

static int32_t max_x;
static int32_t max_y;
static bool hw_initialized = false;
static gmu_mouse_t shared_mouse = {0};

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static bool wait_input_clear(void) {
    for (uint32_t i = 0; i < 100000; i++) {
        if (!(inb(PS2_STATUS) & STATUS_INPUT_FULL))
            return true;
    }
    return false;
}

static bool wait_output_ready(void) {
    for (uint32_t i = 0; i < 100000; i++) {
        if (inb(PS2_STATUS) & STATUS_OUTPUT_FULL)
            return true;
    }
    return false;
}

gmu_mouse_t *gmu_mouse_get_state(void) {
    return &shared_mouse;
}

bool gmu_mouse_init(gmu_mouse_t *mouse,
                    uint64_t screen_width,
                    uint64_t screen_height) {
    if (!mouse || !screen_width || !screen_height)
        return false;

    max_x = (int32_t)screen_width - 1;
    max_y = (int32_t)screen_height - 1;

    if (hw_initialized && shared_mouse.initialized) {
        if (shared_mouse.x < 0) shared_mouse.x = 0;
        if (shared_mouse.y < 0) shared_mouse.y = 0;
        if (shared_mouse.x > max_x) shared_mouse.x = max_x;
        if (shared_mouse.y > max_y) shared_mouse.y = max_y;
        packet_index = 0;
        gmu_ps2_flush_mouse();
        *mouse = shared_mouse;
        return true;
    }

    shared_mouse.x = (int32_t)(screen_width / 2);
    shared_mouse.y = (int32_t)(screen_height / 2);
    shared_mouse.buttons = 0;
    shared_mouse.initialized = false;
    packet_index = 0;

    gmu_ps2_flush();

    /* Enable the PS/2 auxiliary mouse port. */
    if (!wait_input_clear())
        return false;
    outb(PS2_COMMAND, 0xA8);

    /* Ensure auxiliary mouse clock is enabled (clear bit 5 of controller config). */
    if (wait_input_clear()) {
        outb(PS2_COMMAND, 0x20);
        if (wait_output_ready()) {
            uint8_t cfg = inb(PS2_DATA);
            cfg = (uint8_t)((cfg | 0x01) & ~0x22);
            if (wait_input_clear()) {
                outb(PS2_COMMAND, 0x60);
                if (wait_input_clear()) {
                    outb(PS2_DATA, cfg);
                }
            }
        }
    }

    gmu_ps2_flush();

    /* Restore default mouse settings. */
    if (!gmu_ps2_mouse_command(0xF6))
        return false;

    /* Enable mouse movement reporting. */
    if (!gmu_ps2_mouse_command(0xF4))
        return false;

    gmu_ps2_flush_mouse();
    hw_initialized = true;
    shared_mouse.initialized = true;
    *mouse = shared_mouse;
    return true;
}

bool gmu_mouse_poll(gmu_mouse_t *mouse) {
    if (!mouse || !mouse->initialized)
        return false;

    uint8_t data;
    bool updated = false;

    /* Drain all pending mouse bytes so rapid sweeps never overflow or lag. */
    while (gmu_ps2_read_mouse_byte(&data)) {
        if (packet_index == 0 && !(data & 0x08))
            continue;

        packet[packet_index++] = data;
        if (packet_index < 3)
            continue;

        packet_index = 0;

        /* Always track button state even if movement overflow occurred. */
        shared_mouse.buttons = packet[0] & 0x07;
        updated = true;

        if (packet[0] & 0xC0)
            continue;

        int32_t dx = (int32_t)packet[1];
        int32_t dy = (int32_t)packet[2];

        /* Sign-extend 9-bit PS/2 deltas using header sign bits. */
        if (packet[0] & 0x10)
            dx |= (int32_t)~0xFF;
        if (packet[0] & 0x20)
            dy |= (int32_t)~0xFF;

        shared_mouse.x += dx;
        shared_mouse.y -= dy;

        if (shared_mouse.x < 0) shared_mouse.x = 0;
        if (shared_mouse.y < 0) shared_mouse.y = 0;
        if (shared_mouse.x > max_x) shared_mouse.x = max_x;
        if (shared_mouse.y > max_y) shared_mouse.y = max_y;
    }

    if (updated) {
        *mouse = shared_mouse;
    }

    return updated;
}
