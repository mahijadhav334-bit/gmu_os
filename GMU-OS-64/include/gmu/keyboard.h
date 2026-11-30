#ifndef GMU_KEYBOARD_H
#define GMU_KEYBOARD_H

#include <stdint.h>
#include <stdbool.h>

#define GMU_KEY_UP       0x100
#define GMU_KEY_DOWN     0x101
#define GMU_KEY_LEFT     0x102
#define GMU_KEY_RIGHT    0x103
#define GMU_KEY_ENTER    0x104
#define GMU_KEY_ESCAPE   0x105
#define GMU_KEY_F2       0x106
#define GMU_KEY_CTRL_S   0x107
#define GMU_KEY_TAB      0x108

void gmu_keyboard_init(void);
uint16_t gmu_keyboard_read_key(void);
char gmu_keyboard_read_char(void);
uint16_t gmu_keyboard_read_text_event(void);

bool gmu_keyboard_is_shift(void);
bool gmu_keyboard_is_ctrl(void);

#endif
