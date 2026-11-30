#include <stdint.h>
#include <stdbool.h>
#include <gmu/desktop.h>
#include <gmu/draw.h>
#include <gmu/font.h>
#include <gmu/keyboard.h>
#include <gmu/ps2.h>
#include <gmu/mouse.h>
#include <gmu/app.h>
#include <gmu/cursor.h>
#include <gmu/piano.h>
#include <gmu/cpumon.h>
#include <gmu/shell.h>
#include <gmu/editor.h>
#include <gmu/speaker.h>
#include <gmu/fs.h>
#include <gmu/timer.h>

#define DESK_BG         0x00101827
#define DESK_PANEL      0x001B263B
#define DESK_TASKBAR    0x000F172A
#define DESK_START_BTN  0x002563EB
#define DESK_START_HL   0x003B82F6
#define DESK_ICON_BG    0x001E293B
#define DESK_ICON_SEL   0x003B82F6
#define DESK_TEXT       0x00F8FAFC
#define DESK_SUBTEXT    0x0094A3B8

typedef struct {
    uint8_t id;
    const char *number_str;
    const char *title;
    const char *desc;
    uint32_t color;
} desktop_item_t;

static const desktop_item_t desktop_items[8] = {
    {0, "[1]", "File Explorer",   "RAM Storage Browser", 0x0038BDF8},
    {1, "[2]", "Text Editor",     "Notepad / Edit File", 0x00A855F7},
    {2, "[3]", "CPU Monitor",     "RDTSC Telemetry",     0x0022C55E},
    {3, "[4]", "Cursor Options",  "Pointer Customizer",  0x00EAB308},
    {4, "[5]", "System Info",     "UEFI Hardware Specs", 0x00EC4899},
    {5, "[6]", "MS-DOS Shell",    "Command Prompt CLI",  0x006366F1},
    {6, "[7]", "Piano Synth",     "PC Speaker Audio",    0x0014B8A6},
    {7, "[8]", "GMU Strike",      "Space Shooter Game",  0x00F97316},
};

static uint64_t selected_icon = 0;
static bool start_menu_active = false;

static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" :: "a"(value), "Nd"(port));
}

static inline void outw(uint16_t port, uint16_t value) {
    __asm__ volatile ("outw %0, %1" :: "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

void gmu_system_restart(gmu_framebuffer_t *fb) {
    gmu_cursor_hide(fb);
    gmu_speaker_off();

    gmu_fb_clear(fb, 0x000F172A);
    uint64_t bx = (fb->width > 480) ? (fb->width - 480) / 2 : 20;
    uint64_t by = (fb->height > 140) ? (fb->height - 140) / 2 : 40;
    gmu_fill_rect(fb, bx, by, 480, 140, 0x001E293B);
    gmu_draw_rect(fb, bx, by, 480, 140, GMU_BLUE);
    gmu_draw_text(fb, bx + 40, by + 42, "RESTARTING GMU OS 64...", GMU_CYAN, 0x001E293B);
    gmu_draw_text(fb, bx + 40, by + 72, "Sending hardware reset signal.", GMU_WHITE, 0x001E293B);

    gmu_sleep_ms(250);
    __asm__ volatile ("cli");

    /* 1. Try 8042 keyboard controller CPU reset */
    for (uint32_t i = 0; i < 100000; i++) {
        if (!(inb(0x64) & 0x02))
            break;
    }
    outb(0x64, 0xFE);

    /* 2. Try PCI reset control register (0xCF9) */
    outb(0xCF9, 0x02);
    outb(0xCF9, 0x06);

    /* 3. Fallback triple fault reset */
    struct __attribute__((packed)) {
        uint16_t limit;
        uint64_t base;
    } null_idt = {0, 0};
    __asm__ volatile ("lidt %0; int $3" :: "m"(null_idt));

    for (;;) __asm__ volatile ("hlt");
}

void gmu_system_shutdown(gmu_framebuffer_t *fb) {
    gmu_cursor_hide(fb);
    gmu_speaker_off();

    gmu_fb_clear(fb, 0x000B1220);
    uint64_t bx = (fb->width > 540) ? (fb->width - 540) / 2 : 20;
    uint64_t by = (fb->height > 160) ? (fb->height - 160) / 2 : 40;
    gmu_fill_rect(fb, bx, by, 540, 160, 0x001E293B);
    gmu_draw_rect(fb, bx, by, 540, 160, 0x00EF4444);
    gmu_draw_text(fb, bx + 40, by + 40, "GMU OS 64 IS SHUTTING DOWN...", 0x00F87171, 0x001E293B);
    gmu_draw_text(fb, bx + 40, by + 72, "It is now safe to close QEMU or power off.", GMU_WHITE, 0x001E293B);
    gmu_draw_text(fb, bx + 40, by + 104, "Student: Mahi Jadhav | USN: U25E01CC022", GMU_CYAN, 0x001E293B);

    gmu_sleep_ms(250);
    __asm__ volatile ("cli");

    /* Standard QEMU PIIX4 (-machine pc), Bochs, Q35, and VirtualBox ACPI shutdown ports */
    outw(0x604, 0x2000);
    outw(0xB004, 0x2000);
    outw(0x600, 0x34);
    outw(0x4004, 0x3400);

    for (;;) __asm__ volatile ("cli; hlt");
}

static void draw_start_menu(gmu_framebuffer_t *fb) {
    if (!start_menu_active) return;

    uint64_t sm_w = 320;
    uint64_t sm_h = 360;
    uint64_t sm_x = 10;
    uint64_t sm_y = fb->height - 48 - sm_h;

    /* Drop Shadow */
    gmu_fill_rect(fb, sm_x + 6, sm_y + 6, sm_w, sm_h, 0x00050810);

    /* Menu Body */
    gmu_fill_rect(fb, sm_x, sm_y, sm_w, sm_h, 0x001E293B);
    gmu_draw_rect(fb, sm_x, sm_y, sm_w, sm_h, GMU_BLUE);

    /* Left Vertical Banner */
    gmu_fill_rect(fb, sm_x, sm_y, 42, sm_h, 0x000F172A);
    gmu_fill_rect(fb, sm_x + 40, sm_y, 2, sm_h, GMU_BLUE);

    /* Vertical text "GMU OS 64" */
    static const char vtext[] = "GMU OS 64";
    for (int i = 0; vtext[i]; i++) {
        gmu_draw_char(fb, sm_x + 16, sm_y + 40 + i * 22, vtext[i], GMU_CYAN, 0x000F172A);
    }

    /* Menu Items */
    const char *menu_labels[] = {
        "[1] File Explorer",
        "[2] Text Editor / Notes",
        "[3] CPU Monitor (TaskMgr)",
        "[4] Cursor & Mouse Options",
        "[5] System Information",
        "[6] MS-DOS Shell / Prompt",
        "[7] Piano Synthesizer",
        "[8] GMU Strike Shooter",
        "-----------------------------",
        "[R] Restart System",
        "[X] Shut Down",
    };

    for (int i = 0; i < 11; i++) {
        uint64_t iy = sm_y + 15 + i * 30;
        uint32_t text_col = (i == 8) ? 0x0064748B : ((i >= 9) ? 0x00F87171 : GMU_WHITE);
        gmu_draw_text(fb, sm_x + 52, iy, menu_labels[i], text_col, 0x001E293B);
    }
}

void gmu_desktop_draw(gmu_framebuffer_t *fb) {
    uint64_t w = fb->width;
    uint64_t h = fb->height;

    gmu_fb_clear(fb, DESK_BG);

    /* Top System Panel */
    gmu_fill_rect(fb, 0, 0, w, 44, DESK_PANEL);
    gmu_fill_rect(fb, 0, 42, w, 2, GMU_BLUE);
    gmu_draw_text(fb, 20, 16, "GMU OS 64 | Operating System with Practice (UE25CS2304) PBL", GMU_WHITE, DESK_PANEL);
    gmu_draw_text(fb, w > 520 ? w - 210 : 20, 16, "SYSTEM READY | 64-BIT UEFI", GMU_GREEN, DESK_PANEL);

    /* Student Identity Badge Banner */
    uint64_t badge_w = (w > 860) ? 820 : w - 40;
    uint64_t badge_x = (w - badge_w) / 2;
    uint64_t badge_y = 56;
    gmu_fill_rect(fb, badge_x, badge_y, badge_w, 42, 0x001E293B);
    gmu_draw_rect(fb, badge_x, badge_y, badge_w, 42, 0x0038BDF8);
    gmu_draw_text(fb, badge_x + 20, badge_y + 14, "Student: Mahi Jadhav | USN: U25E01CC022 | Section: CSE-CC | GM University, Davanagere", 0x0038BDF8, 0x001E293B);

    /* 2x4 Desktop App Grid */
    uint64_t grid_x = badge_x;
    uint64_t grid_y = 115;
    uint64_t col_w = (badge_w - 60) / 4;
    uint64_t row_h = 135;

    for (int i = 0; i < 8; i++) {
        int row = i / 4;
        int col = i % 4;
        uint64_t ix = grid_x + col * (col_w + 20);
        uint64_t iy = grid_y + row * (row_h + 15);

        bool is_sel = (selected_icon == (uint64_t)i);

        /* Icon Tile Card */
        gmu_fill_rect(fb, ix, iy, col_w, row_h, is_sel ? 0x002563EB : DESK_ICON_BG);
        gmu_draw_rect(fb, ix, iy, col_w, row_h, is_sel ? GMU_WHITE : 0x00334155);

        /* Badge Icon Box */
        uint64_t box_size = 42;
        uint64_t box_x = ix + (col_w - box_size) / 2;
        uint64_t box_y = iy + 16;
        gmu_fill_rect(fb, box_x, box_y, box_size, box_size, desktop_items[i].color);
        gmu_draw_rect(fb, box_x, box_y, box_size, box_size, GMU_WHITE);

        /* Key shortcut label */
        gmu_draw_text(fb, box_x + 12, box_y + 17, desktop_items[i].number_str, GMU_WHITE, desktop_items[i].color);

        /* Title & Description */
        gmu_draw_text(fb, ix + 12, iy + 74, desktop_items[i].title, GMU_WHITE, is_sel ? 0x002563EB : DESK_ICON_BG);
        gmu_draw_text(fb, ix + 12, iy + 96, desktop_items[i].desc, is_sel ? 0x00E2E8F0 : DESK_SUBTEXT, is_sel ? 0x002563EB : DESK_ICON_BG);
    }

    /* Welcome / Navigation Hint Banner */
    uint64_t hint_y = grid_y + 2 * (row_h + 15) + 10;
    gmu_fill_rect(fb, badge_x, hint_y, badge_w, 54, 0x001B263B);
    gmu_draw_rect(fb, badge_x, hint_y, badge_w, 54, GMU_BLUE);
    gmu_draw_text(fb, badge_x + 20, hint_y + 10, "Desktop: [1-8] Launch App | [S] Start Menu | [R] Restart | [X] Shut Down | Arrows+Enter", GMU_CYAN, 0x001B263B);
    gmu_draw_text(fb, badge_x + 20, hint_y + 30, "Mouse: Click inside QEMU window to lock cursor (Ctrl+Alt+G releases); click any icon.", 0x0094A3B8, 0x001B263B);

    /* Microsoft Windows Style Taskbar (Bottom) */
    uint64_t tb_y = h - 44;
    gmu_fill_rect(fb, 0, tb_y, w, 44, DESK_TASKBAR);
    gmu_fill_rect(fb, 0, tb_y, w, 2, GMU_BLUE);

    /* [Start (S)] Button */
    gmu_fill_rect(fb, 8, tb_y + 5, 96, 34, start_menu_active ? DESK_START_HL : DESK_START_BTN);
    gmu_draw_rect(fb, 8, tb_y + 5, 96, 34, GMU_WHITE);
    gmu_draw_text(fb, 18, tb_y + 18, "Start (S)", GMU_WHITE, start_menu_active ? DESK_START_HL : DESK_START_BTN);

    /* Quick Launch Shortcuts */
    const char *ql_labels[] = {"[1]Files", "[2]Edit", "[3]CPU", "[4]Cur", "[5]Info", "[6]Shell", "[7]Piano", "[8]Game"};
    uint64_t ql_start = 114;
    for (int i = 0; i < 8; i++) {
        uint64_t qx = ql_start + i * 68;
        if (qx + 64 > w - 240) break;

        bool active = (selected_icon == (uint64_t)i);
        gmu_fill_rect(fb, qx, tb_y + 6, 64, 32, active ? 0x002563EB : 0x001E293B);
        gmu_draw_rect(fb, qx, tb_y + 6, 64, 32, active ? GMU_CYAN : 0x00334155);
        gmu_draw_text(fb, qx + 6, tb_y + 18, ql_labels[i], GMU_WHITE, active ? 0x002563EB : 0x001E293B);
    }

    /* System Tray (Right Side) */
    uint64_t tray_x = (w > 260) ? w - 250 : w - 100;
    gmu_fill_rect(fb, tray_x, tb_y + 6, 240, 32, 0x001E293B);
    gmu_draw_rect(fb, tray_x, tb_y + 6, 240, 32, 0x00334155);
    gmu_draw_text(fb, tray_x + 12, tb_y + 18, "Mahi Jadhav | U25E01CC022", GMU_CYAN, 0x001E293B);

    /* Start Menu Popup (if active) */
    draw_start_menu(fb);
}

static void launch_app(gmu_framebuffer_t *fb, uint64_t index,
                       gmu_mouse_t *mouse, bool mouse_ready) {
    gmu_cursor_hide(fb);

    switch (index) {
        case 0: /* File Manager */
            gmu_app_launch(GMU_APP_FILE_MANAGER, fb);
            break;
        case 1: /* Text Editor */
            gmu_app_launch(GMU_APP_EDITOR, fb);
            break;
        case 2: /* CPU Monitor */
            gmu_cpumon_run(fb);
            break;
        case 3: /* Cursor Options */
            gmu_cursor_options_run(fb);
            break;
        case 4: /* System Information */
            {
                gmu_fb_clear(fb, 0x000F172A);
                gmu_fill_rect(fb, 40, 40, fb->width - 80, fb->height - 80, 0x001E293B);
                gmu_draw_rect(fb, 40, 40, fb->width - 80, fb->height - 80, GMU_BLUE);
                gmu_draw_text(fb, 70, 70, "GMU OS 64 SYSTEM SPECIFICATIONS", GMU_CYAN, 0x001E293B);
                gmu_draw_text(fb, 70, 110, "Operating System : GMU OS 64 (Long Mode x86-64)", GMU_WHITE, 0x001E293B);
                gmu_draw_text(fb, 70, 135, "Course           : UE25CS2304 Operating System with Practice (PBL)", GMU_WHITE, 0x001E293B);
                gmu_draw_text(fb, 70, 160, "Student Developer: Mahi Jadhav | USN: U25E01CC022 | Section: CSE-CC", GMU_GREEN, 0x001E293B);
                gmu_draw_text(fb, 70, 185, "University       : GM University, Davanagere (2025-26)", GMU_WHITE, 0x001E293B);
                gmu_draw_text(fb, 70, 210, "Boot Protocol    : Limine UEFI 64-Bit Bootloader", GMU_WHITE, 0x001E293B);
                gmu_draw_text(fb, 70, 235, "Graphics Mode    : 32-bpp High-Resolution Linear Framebuffer", GMU_WHITE, 0x001E293B);
                gmu_draw_text(fb, 70, 260, "Audio Subsystem  : 8254 PIT PC Speaker Synthesizer (Ports 42h/43h/61h)", GMU_WHITE, 0x001E293B);
                gmu_draw_text(fb, 70, 285, "Storage          : RAM Filesystem with Directory Tree Support", GMU_WHITE, 0x001E293B);
                gmu_draw_text(fb, 70, 330, "Press ENTER or ESC to return to Desktop...", GMU_CYAN, 0x001E293B);

                gmu_keyboard_init();
                for (;;) {
                    uint16_t k = gmu_keyboard_read_key();
                    if (k == GMU_KEY_ENTER || k == GMU_KEY_ESCAPE || k == '\n' || k == ' ') break;
                    gmu_sleep_ms(15);
                }
            }
            break;
        case 5: /* MS-DOS Shell */
            gmu_shell_run(fb);
            break;
        case 6: /* Piano Synthesizer */
            gmu_piano_run(fb);
            break;
        case 7: /* GMU Strike Shooter */
            gmu_app_launch(GMU_APP_SHOOTER, fb);
            break;
    }

    start_menu_active = false;
    gmu_keyboard_init();
    gmu_ps2_flush_mouse();
    if (mouse && mouse_ready) {
        *mouse = *gmu_mouse_get_state();
    }
    gmu_desktop_draw(fb);
    if (mouse && mouse_ready) {
        gmu_cursor_show(fb, mouse->x, mouse->y);
    }
}

void gmu_desktop_run(gmu_framebuffer_t *fb) {
    gmu_mouse_t mouse = {0};
    bool mouse_ready = gmu_mouse_init(&mouse, fb->width, fb->height);
    uint8_t prev_buttons = 0;

    gmu_keyboard_init();
    selected_icon = 0;
    start_menu_active = false;

    gmu_desktop_draw(fb);

    if (mouse_ready) {
        gmu_cursor_show(fb, mouse.x, mouse.y);
    }

    for (;;) {
        bool need_redraw = false;

        /* Mouse Event Handling */
        if (mouse_ready && gmu_mouse_poll(&mouse)) {
            bool left_click = (mouse.buttons & 1) && !(prev_buttons & 1);
            prev_buttons = mouse.buttons;

            gmu_cursor_hide(fb);
            gmu_cursor_show(fb, mouse.x, mouse.y);

            if (left_click) {
                uint64_t tb_y = fb->height - 44;
                uint64_t sm_y = fb->height - 48 - 360;

                /* Click on [Start (S)] button */
                if (mouse.x >= 8 && mouse.x <= 104 && mouse.y >= (int32_t)(tb_y + 5) && mouse.y <= (int32_t)(tb_y + 39)) {
                    start_menu_active = !start_menu_active;
                    need_redraw = true;
                }
                /* Click on Start Menu items */
                else if (start_menu_active && mouse.x >= 10 && mouse.x <= 330 &&
                         mouse.y >= (int32_t)sm_y && mouse.y <= (int32_t)(fb->height - 48)) {
                    int rel_y = mouse.y - (int32_t)(sm_y + 10);
                    int item = (rel_y >= 0) ? (rel_y / 30) : -1;
                    if (item >= 0 && item < 8) {
                        selected_icon = (uint64_t)item;
                        launch_app(fb, (uint64_t)item, &mouse, mouse_ready);
                        prev_buttons = mouse.buttons;
                        continue;
                    } else if (item == 9) {
                        gmu_system_restart(fb);
                    } else if (item == 10) {
                        gmu_system_shutdown(fb);
                    }
                }
                /* Click on Quick Launch taskbar items */
                else if (mouse.y >= (int32_t)(tb_y + 6) && mouse.y <= (int32_t)(tb_y + 38)) {
                    uint64_t ql_start = 114;
                    bool launched = false;
                    for (int i = 0; i < 8; i++) {
                        uint64_t qx = ql_start + i * 68;
                        if (qx + 64 > fb->width - 240) break;
                        if (mouse.x >= (int32_t)qx && mouse.x <= (int32_t)(qx + 64)) {
                            selected_icon = (uint64_t)i;
                            launch_app(fb, (uint64_t)i, &mouse, mouse_ready);
                            prev_buttons = mouse.buttons;
                            launched = true;
                            break;
                        }
                    }
                    if (launched) continue;
                }
                /* Click on 2x4 Desktop App Grid */
                else {
                    uint64_t badge_w = (fb->width > 860) ? 820 : fb->width - 40;
                    uint64_t grid_x = (fb->width - badge_w) / 2;
                    uint64_t grid_y = 115;
                    uint64_t col_w = (badge_w - 60) / 4;
                    uint64_t row_h = 135;
                    bool launched = false;

                    for (int i = 0; i < 8; i++) {
                        int row = i / 4;
                        int col = i % 4;
                        uint64_t ix = grid_x + col * (col_w + 20);
                        uint64_t iy = grid_y + row * (row_h + 15);

                        if (mouse.x >= (int32_t)ix && mouse.x <= (int32_t)(ix + col_w) &&
                            mouse.y >= (int32_t)iy && mouse.y <= (int32_t)(iy + row_h)) {
                            selected_icon = (uint64_t)i;
                            launch_app(fb, (uint64_t)i, &mouse, mouse_ready);
                            prev_buttons = mouse.buttons;
                            launched = true;
                            break;
                        }
                    }
                    if (launched) continue;

                    if (start_menu_active) {
                        start_menu_active = false;
                        need_redraw = true;
                    }
                }
            }
        }

        /* Keyboard Event Handling */
        uint16_t key = gmu_keyboard_read_key();

        if (key == GMU_KEY_LEFT) {
            selected_icon = (selected_icon + 7) % 8;
            need_redraw = true;
        } else if (key == GMU_KEY_RIGHT) {
            selected_icon = (selected_icon + 1) % 8;
            need_redraw = true;
        } else if (key == GMU_KEY_UP || key == GMU_KEY_DOWN) {
            selected_icon = (selected_icon + 4) % 8;
            need_redraw = true;
        } else if (key == GMU_KEY_ENTER || key == '\n') {
            launch_app(fb, selected_icon, &mouse, mouse_ready);
            prev_buttons = mouse.buttons;
            continue;
        } else if (key == 'S' || key == 's') {
            start_menu_active = !start_menu_active;
            need_redraw = true;
        } else if (key == GMU_KEY_ESCAPE) {
            if (start_menu_active) {
                start_menu_active = false;
                need_redraw = true;
            }
        } else if (key >= '1' && key <= '8') {
            selected_icon = (uint64_t)(key - '1');
            launch_app(fb, selected_icon, &mouse, mouse_ready);
            prev_buttons = mouse.buttons;
            continue;
        } else if (key == 'F' || key == 'f') {
            launch_app(fb, 0, &mouse, mouse_ready);
            continue;
        } else if (key == 'E' || key == 'e') {
            launch_app(fb, 1, &mouse, mouse_ready);
            continue;
        } else if (key == 'T' || key == 't') {
            launch_app(fb, 2, &mouse, mouse_ready);
            continue;
        } else if (key == 'C' || key == 'c') {
            launch_app(fb, 3, &mouse, mouse_ready);
            continue;
        } else if (key == 'I' || key == 'i') {
            launch_app(fb, 4, &mouse, mouse_ready);
            continue;
        } else if (key == 'D' || key == 'd') {
            launch_app(fb, 5, &mouse, mouse_ready);
            continue;
        } else if (key == 'P' || key == 'p' || key == 'M' || key == 'm') {
            launch_app(fb, 6, &mouse, mouse_ready);
            continue;
        } else if (key == 'G' || key == 'g') {
            launch_app(fb, 7, &mouse, mouse_ready);
            continue;
        } else if (key == 'R' || key == 'r') {
            gmu_system_restart(fb);
        } else if (key == 'X' || key == 'x') {
            gmu_system_shutdown(fb);
        }

        if (need_redraw) {
            gmu_cursor_hide(fb);
            gmu_desktop_draw(fb);
            if (mouse_ready) {
                gmu_cursor_show(fb, mouse.x, mouse.y);
            }
        }

        gmu_sleep_ms(10);
    }
}
