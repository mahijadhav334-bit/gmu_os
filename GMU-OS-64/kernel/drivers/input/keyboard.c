#include <stdint.h>
#include <stdbool.h>
#include <gmu/keyboard.h>
#include <gmu/ps2.h>

static const char scancode_lower[128] = {
    [0x02] = '1', [0x03] = '2', [0x04] = '3',
    [0x05] = '4', [0x06] = '5', [0x07] = '6',
    [0x08] = '7', [0x09] = '8', [0x0A] = '9',
    [0x0B] = '0', [0x0C] = '-', [0x0D] = '=',
    [0x0E] = '\b',

    [0x10] = 'q', [0x11] = 'w', [0x12] = 'e',
    [0x13] = 'r', [0x14] = 't', [0x15] = 'y',
    [0x16] = 'u', [0x17] = 'i', [0x18] = 'o',
    [0x19] = 'p', [0x1A] = '[', [0x1B] = ']',
    [0x1C] = '\n',

    [0x1E] = 'a', [0x1F] = 's', [0x20] = 'd',
    [0x21] = 'f', [0x22] = 'g', [0x23] = 'h',
    [0x24] = 'j', [0x25] = 'k', [0x26] = 'l',
    [0x27] = ';', [0x28] = '\'', [0x29] = '`',
    [0x2B] = '\\',

    [0x2C] = 'z', [0x2D] = 'x', [0x2E] = 'c',
    [0x2F] = 'v', [0x30] = 'b', [0x31] = 'n',
    [0x32] = 'm', [0x33] = ',', [0x34] = '.',
    [0x35] = '/',

    [0x39] = ' ',
};

static const char scancode_shifted[128] = {
    [0x02] = '!', [0x03] = '@', [0x04] = '#',
    [0x05] = '$', [0x06] = '%', [0x07] = '^',
    [0x08] = '&', [0x09] = '*', [0x0A] = '(',
    [0x0B] = ')', [0x0C] = '_', [0x0D] = '+',
    [0x0E] = '\b',

    [0x10] = 'Q', [0x11] = 'W', [0x12] = 'E',
    [0x13] = 'R', [0x14] = 'T', [0x15] = 'Y',
    [0x16] = 'U', [0x17] = 'I', [0x18] = 'O',
    [0x19] = 'P', [0x1A] = '{', [0x1B] = '}',
    [0x1C] = '\n',

    [0x1E] = 'A', [0x1F] = 'S', [0x20] = 'D',
    [0x21] = 'F', [0x22] = 'G', [0x23] = 'H',
    [0x24] = 'J', [0x25] = 'K', [0x26] = 'L',
    [0x27] = ':', [0x28] = '"', [0x29] = '~',
    [0x2B] = '|',

    [0x2C] = 'Z', [0x2D] = 'X', [0x2E] = 'C',
    [0x2F] = 'V', [0x30] = 'B', [0x31] = 'N',
    [0x32] = 'M', [0x33] = '<', [0x34] = '>',
    [0x35] = '?',

    [0x39] = ' ',
};

static int extended_prefix = 0;
static bool shift_held = false;
static bool ctrl_held = false;
static bool caps_lock = false;

void gmu_keyboard_init(void) {
    extended_prefix = 0;
}

bool gmu_keyboard_is_shift(void) {
    return shift_held;
}

bool gmu_keyboard_is_ctrl(void) {
    return ctrl_held;
}

static uint16_t read_raw_event(bool preserve_case) {
    uint8_t code;

    while (gmu_ps2_read_keyboard_byte(&code)) {
        if (code == 0xE0) {
            extended_prefix = 1;
            continue;
        }

        if (code == 0x2A || code == 0x36) {
            shift_held = true;
            continue;
        }
        if (code == 0xAA || code == 0xB6) {
            shift_held = false;
            continue;
        }
        if (code == 0x1D) {
            ctrl_held = true;
            extended_prefix = 0;
            continue;
        }
        if (code == 0x9D) {
            ctrl_held = false;
            extended_prefix = 0;
            continue;
        }

        if (code & 0x80) {
            extended_prefix = 0;
            continue;
        }

        if (extended_prefix) {
            extended_prefix = 0;

            switch (code) {
                case 0x48: return GMU_KEY_UP;
                case 0x50: return GMU_KEY_DOWN;
                case 0x4B: return GMU_KEY_LEFT;
                case 0x4D: return GMU_KEY_RIGHT;
                case 0x1C: return GMU_KEY_ENTER;
                default: continue;
            }
        }

        if (code == 0x3A) {
            caps_lock = !caps_lock;
            continue;
        }
        if (code == 0x01)
            return GMU_KEY_ESCAPE;
        if (code == 0x1C)
            return GMU_KEY_ENTER;
        if (code == 0x0F)
            return GMU_KEY_TAB;
        if (code == 0x3C)
            return GMU_KEY_F2;

        if (ctrl_held && code == 0x1F)
            return GMU_KEY_CTRL_S;

        if (shift_held) {
            char c = scancode_shifted[code];
            if (!preserve_case && c >= 'a' && c <= 'z') c -= 32;
            return (uint8_t)c;
        }

        char c = scancode_lower[code];
        if (!preserve_case) {
            if (c >= 'a' && c <= 'z') c -= 32;
        } else if (caps_lock && c >= 'a' && c <= 'z') {
            c -= 32;
        }
        if (c != 0)
            return (uint8_t)c;
    }

    return 0;
}

uint16_t gmu_keyboard_read_key(void) {
    return read_raw_event(false);
}

uint16_t gmu_keyboard_read_text_event(void) {
    return read_raw_event(true);
}

char gmu_keyboard_read_char(void) {
    uint16_t key = gmu_keyboard_read_key();

    if (key == GMU_KEY_ENTER)
        return '\n';

    if (key <= 0xFF)
        return (char)key;

    return 0;
}
