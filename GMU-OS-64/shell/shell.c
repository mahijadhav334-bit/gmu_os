#include <stdint.h>
#include <stdbool.h>
#include <gmu/shell.h>
#include <gmu/keyboard.h>
#include <gmu/font.h>
#include <gmu/draw.h>
#include <gmu/desktop.h>
#include <gmu/app.h>
#include <gmu/fs.h>
#include <gmu/piano.h>
#include <gmu/cpumon.h>
#include <gmu/cursor.h>
#include <gmu/editor.h>
#include <gmu/timer.h>

#define TERM_BG     0x000B1220
#define TERM_PANEL  0x001B263B
#define TERM_TEXT   0x00E2E8F0
#define TERM_GREEN  0x0022C55E
#define TERM_CYAN   0x0006B6D4
#define TERM_YELLOW 0x00EAB308
#define TERM_RED    0x00EF4444

#define MAX_INPUT   64
#define LINE_HEIGHT 14

static uint64_t cursor_y;

static void print_line(gmu_framebuffer_t *fb, const char *text, uint32_t color) {
    if (cursor_y + LINE_HEIGHT >= fb->height - 20) {
        gmu_fb_clear(fb, TERM_BG);
        cursor_y = 20;
        gmu_draw_text(fb, 20, cursor_y, "GMU OS 64 COMMAND PROMPT", TERM_CYAN, TERM_BG);
        cursor_y += 24;
    }

    gmu_draw_text(fb, 20, cursor_y, text, color, TERM_BG);
    cursor_y += LINE_HEIGHT;
}

static char to_upper(char c) {
    if (c >= 'a' && c <= 'z') return c - 32;
    return c;
}

static bool str_case_equals(const char *a, const char *b) {
    while (*a && *b) {
        if (to_upper(*a) != to_upper(*b))
            return false;
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

static bool str_case_starts_with(const char *str, const char *prefix) {
    while (*prefix) {
        if (to_upper(*str) != to_upper(*prefix))
            return false;
        str++;
        prefix++;
    }
    return true;
}

static void cmd_dir(gmu_framebuffer_t *fb) {
    print_line(fb, " Volume in drive C is GMU_RAMDISK", TERM_CYAN);
    print_line(fb, " Directory of C:\\", TERM_TEXT);
    print_line(fb, "", TERM_TEXT);

    uint16_t file_count = 0;
    for (uint16_t i = 1; i < GMU_FS_MAX_NODES; i++) {
        const gmu_fs_node_t *node = gmu_fs_get(i);
        if (node && node->used && node->parent == GMU_FS_ROOT_ID) {
            char entry[64];
            int pos = 0;

            if (node->type == GMU_FS_DIRECTORY) {
                const char *d = "<DIR>      ";
                while (*d) entry[pos++] = *d++;
            } else {
                const char *f = "     FILE  ";
                while (*f) entry[pos++] = *f++;
            }

            const char *name = node->name;
            while (*name && pos < 40) entry[pos++] = *name++;
            entry[pos] = '\0';

            print_line(fb, entry, (node->type == GMU_FS_DIRECTORY) ? TERM_YELLOW : TERM_TEXT);
            file_count++;
        }
    }

    if (file_count == 0) {
        print_line(fb, " (Directory is empty)", 0x0094A3B8);
    }
}

static uint16_t find_file_in_root(const char *filename) {
    while (*filename == ' ') filename++;
    if (*filename == '\0') return 0;

    for (uint16_t i = 1; i < GMU_FS_MAX_NODES; i++) {
        const gmu_fs_node_t *node = gmu_fs_get(i);
        if (node && node->used && node->parent == GMU_FS_ROOT_ID && node->type == GMU_FS_FILE) {
            if (str_case_equals(node->name, filename)) {
                return i;
            }
        }
    }
    return 0;
}

static void cmd_cat(gmu_framebuffer_t *fb, const char *filename) {
    while (*filename == ' ') filename++;
    if (*filename == '\0') {
        print_line(fb, "Usage: cat <filename> or type <filename>", TERM_RED);
        return;
    }

    uint16_t id = find_file_in_root(filename);
    const gmu_fs_node_t *target = id ? gmu_fs_get(id) : 0;

    if (!target) {
        print_line(fb, "File not found.", TERM_RED);
        return;
    }

    char line_buf[128];
    uint32_t buf_idx = 0;
    for (uint32_t i = 0; i < target->size; i++) {
        char ch = (char)target->data[i];
        if (ch == '\n' || ch == '\r') {
            if (buf_idx > 0) {
                line_buf[buf_idx] = '\0';
                print_line(fb, line_buf, TERM_TEXT);
                buf_idx = 0;
            }
        } else if (buf_idx < sizeof(line_buf) - 1) {
            line_buf[buf_idx++] = ch;
        }
    }
    if (buf_idx > 0) {
        line_buf[buf_idx] = '\0';
        print_line(fb, line_buf, TERM_TEXT);
    }
}

static bool execute_command(gmu_framebuffer_t *fb, const char *command) {
    while (*command == ' ') command++;
    if (*command == '\0') return true;

    if (str_case_equals(command, "HELP") || str_case_equals(command, "?")) {
        print_line(fb, "AVAILABLE COMMANDS (CASE-INSENSITIVE):", TERM_CYAN);
        print_line(fb, "  HELP, ?          - Display this command summary", TERM_TEXT);
        print_line(fb, "  DIR, LS          - List directory files & folders", TERM_TEXT);
        print_line(fb, "  CAT, TYPE <file> - Display content of text file", TERM_TEXT);
        print_line(fb, "  EDIT [file]      - Open file in Text Editor", TERM_TEXT);
        print_line(fb, "  INFO, ABOUT      - OS and Student PBL metadata", TERM_TEXT);
        print_line(fb, "  VERSION, VER     - Operating system version", TERM_TEXT);
        print_line(fb, "  CLEAR, CLS       - Clear the screen", TERM_TEXT);
        print_line(fb, "  DESKTOP, EXIT    - Return to Graphical Desktop", TERM_TEXT);
        print_line(fb, "  PIANO, MUSIC     - PC Speaker Music Synthesizer", TERM_TEXT);
        print_line(fb, "  CPU, CPUMON      - Real-Time CPU Monitor", TERM_TEXT);
        print_line(fb, "  CURSOR           - Cursor & Mouse Customizer", TERM_TEXT);
        print_line(fb, "  FILES, FILEMAN   - GUI File Manager", TERM_TEXT);
        print_line(fb, "  STRIKE           - Arcade Space Shooter Game", TERM_TEXT);
        print_line(fb, "  RESTART, SHUTDOWN- Reboot or Power Off System", TERM_TEXT);
    } else if (str_case_equals(command, "DIR") || str_case_equals(command, "LS")) {
        cmd_dir(fb);
    } else if (str_case_starts_with(command, "CAT ")) {
        cmd_cat(fb, command + 4);
    } else if (str_case_starts_with(command, "TYPE ")) {
        cmd_cat(fb, command + 5);
    } else if (str_case_equals(command, "EDIT") || str_case_starts_with(command, "EDIT ")) {
        const char *fname = command + 4;
        while (*fname == ' ') fname++;
        if (*fname) {
            uint16_t id = find_file_in_root(fname);
            if (id) gmu_editor_open_node(fb, id);
            else {
                int32_t created = gmu_fs_create(GMU_FS_ROOT_ID, fname, GMU_FS_FILE);
                if (created > 0) gmu_editor_open_node(fb, (uint16_t)created);
                else gmu_editor_run(fb);
            }
        } else {
            gmu_editor_run(fb);
        }
        gmu_fb_clear(fb, TERM_BG);
        cursor_y = 20;
        print_line(fb, "Returned to GMU OS 64 Command Prompt.", TERM_GREEN);
    } else if (str_case_equals(command, "INFO") || str_case_equals(command, "ABOUT")) {
        print_line(fb, "==========================================================", TERM_CYAN);
        print_line(fb, "GMU OS 64 - Long Mode 64-Bit Modern Operating System", TERM_YELLOW);
        print_line(fb, "Course     : UE25CS2304 Operating System with Practice (PBL)", TERM_TEXT);
        print_line(fb, "Developer  : Mahi Jadhav", TERM_GREEN);
        print_line(fb, "USN        : U25E01CC022", TERM_GREEN);
        print_line(fb, "Section    : CSE-CC", TERM_GREEN);
        print_line(fb, "University : GM University, Davanagere (2025-26)", TERM_TEXT);
        print_line(fb, "Boot Mode  : UEFI x86-64 (Limine Protocol)", TERM_TEXT);
        print_line(fb, "Graphics   : 32-bpp Linear High-Resolution Framebuffer", TERM_TEXT);
        print_line(fb, "==========================================================", TERM_CYAN);
    } else if (str_case_equals(command, "VERSION") || str_case_equals(command, "VER")) {
        print_line(fb, "GMU OS 64 (UEFI Long Mode) Version 0.1 PBL Edition", TERM_CYAN);
    } else if (str_case_equals(command, "CLEAR") || str_case_equals(command, "CLS")) {
        gmu_fb_clear(fb, TERM_BG);
        cursor_y = 20;
    } else if (str_case_equals(command, "DESKTOP") || str_case_equals(command, "EXIT") || str_case_equals(command, "QUIT")) {
        return false;
    } else if (str_case_equals(command, "RESTART") || str_case_equals(command, "REBOOT")) {
        gmu_system_restart(fb);
    } else if (str_case_equals(command, "SHUTDOWN") || str_case_equals(command, "POWEROFF")) {
        gmu_system_shutdown(fb);
    } else if (str_case_equals(command, "PIANO") || str_case_equals(command, "MUSIC")) {
        gmu_piano_run(fb);
        gmu_fb_clear(fb, TERM_BG);
        cursor_y = 20;
        print_line(fb, "Returned to GMU OS 64 Command Prompt.", TERM_GREEN);
    } else if (str_case_equals(command, "CPU") || str_case_equals(command, "CPUMON") || str_case_equals(command, "TASKMGR")) {
        gmu_cpumon_run(fb);
        gmu_fb_clear(fb, TERM_BG);
        cursor_y = 20;
        print_line(fb, "Returned to GMU OS 64 Command Prompt.", TERM_GREEN);
    } else if (str_case_equals(command, "CURSOR")) {
        gmu_cursor_options_run(fb);
        gmu_fb_clear(fb, TERM_BG);
        cursor_y = 20;
        print_line(fb, "Returned to GMU OS 64 Command Prompt.", TERM_GREEN);
    } else if (str_case_equals(command, "FILES") || str_case_equals(command, "FILEMAN")) {
        if (!gmu_app_launch(GMU_APP_FILE_MANAGER, fb)) {
            print_line(fb, "Could not launch File Manager.", TERM_RED);
        }
        gmu_fb_clear(fb, TERM_BG);
        cursor_y = 20;
        print_line(fb, "Returned to GMU OS 64 Command Prompt.", TERM_GREEN);
    } else if (str_case_equals(command, "STRIKE")) {
        if (!gmu_app_launch(GMU_APP_SHOOTER, fb)) {
            print_line(fb, "Could not launch GMU Strike.", TERM_RED);
        }
        gmu_fb_clear(fb, TERM_BG);
        cursor_y = 20;
        print_line(fb, "Returned to GMU OS 64 Command Prompt.", TERM_GREEN);
    } else {
        print_line(fb, "Unknown command. Type HELP for available commands.", TERM_RED);
    }

    return true;
}

static void draw_prompt_line(gmu_framebuffer_t *fb, uint64_t line_y,
                             const char *input, uint64_t length) {
    const uint64_t input_x = 56;
    gmu_fill_rect(fb, 20, line_y, fb->width - 40, LINE_HEIGHT, TERM_BG);
    gmu_draw_text(fb, 20, line_y, "C:\\> ", TERM_GREEN, TERM_BG);
    if (length > 0) {
        gmu_draw_text(fb, input_x, line_y, input, TERM_TEXT, TERM_BG);
    }
    gmu_draw_char(fb, input_x + length * 6, line_y, '_', TERM_CYAN, TERM_BG);
}

void gmu_shell_run(gmu_framebuffer_t *fb) {
    char input[MAX_INPUT];
    uint64_t length = 0;

    gmu_fb_clear(fb, TERM_BG);
    cursor_y = 20;

    print_line(fb, "==========================================================", TERM_CYAN);
    print_line(fb, "GMU OS 64 COMMAND PROMPT - PBL EDITION", TERM_YELLOW);
    print_line(fb, "Mahi Jadhav | USN: U25E01CC022 | Section: CSE-CC", TERM_GREEN);
    print_line(fb, "Type HELP for commands, or DESKTOP to return to GUI.", TERM_TEXT);
    print_line(fb, "==========================================================", TERM_CYAN);
    print_line(fb, "", TERM_TEXT);

    gmu_keyboard_init();

    for (;;) {
        print_line(fb, "C:\\> ", TERM_GREEN);

        uint64_t line_y = cursor_y - LINE_HEIGHT;
        const uint64_t input_x = 56;

        length = 0;
        input[0] = '\0';
        draw_prompt_line(fb, line_y, input, length);

        for (;;) {
            uint16_t key = gmu_keyboard_read_key();

            if (!key) {
                gmu_sleep_ms(10);
                continue;
            }

            if (key == GMU_KEY_ESCAPE) {
                return;
            }

            if (key == GMU_KEY_ENTER || key == '\n') {
                gmu_draw_char(fb, input_x + length * 6, line_y, ' ', TERM_TEXT, TERM_BG);
                input[length] = '\0';
                break;
            }

            if (key == '\b') {
                if (length > 0) {
                    length--;
                    input[length] = '\0';
                    draw_prompt_line(fb, line_y, input, length);
                }
                continue;
            }

            if (key >= 32 && key <= 126 && length < MAX_INPUT - 1 &&
                input_x + (length + 2) * 6 < fb->width - 20) {
                input[length++] = (char)key;
                input[length] = '\0';
                draw_prompt_line(fb, line_y, input, length);
            }
        }

        if (!execute_command(fb, input)) {
            break;
        }
    }
}
