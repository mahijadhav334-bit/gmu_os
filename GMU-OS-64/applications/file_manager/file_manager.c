#include <stdint.h>
#include <stdbool.h>
#include <gmu/file_manager.h>
#include <gmu/fs.h>
#include <gmu/draw.h>
#include <gmu/font.h>
#include <gmu/keyboard.h>
#include <gmu/mouse.h>
#include <gmu/cursor.h>
#include <gmu/editor.h>
#include <gmu/timer.h>

#define FM_BG       0x00101827
#define FM_PANEL    0x001B263B
#define FM_SELECTED 0x003B82F6
#define FM_MUTED    0x0094A3B8
#define FM_BTN      0x00334155

static uint16_t current_dir;
static uint16_t selected_index;
static uint16_t visible_count;

static int32_t get_child(uint16_t parent, uint16_t index) {
    uint16_t found = 0;

    for (uint16_t id = 1; id < GMU_FS_MAX_NODES; id++) {
        const gmu_fs_node_t *node = gmu_fs_get(id);

        if (!node || node->parent != parent)
            continue;

        if (found == index)
            return id;

        found++;
    }

    return -1;
}

static void draw_button(gmu_framebuffer_t *fb, uint64_t x, uint64_t y,
                        uint64_t w, uint64_t h, const char *label,
                        uint32_t bg) {
    gmu_fill_rect(fb, x, y, w, h, bg);
    gmu_draw_rect(fb, x, y, w, h, GMU_WHITE);
    gmu_draw_text(fb, x + 8, y + 8, label, GMU_WHITE, bg);
}

static void draw_file_manager(gmu_framebuffer_t *fb) {
    const gmu_fs_node_t *directory = gmu_fs_get(current_dir);

    gmu_fb_clear(fb, FM_BG);

    /* Top Header */
    gmu_fill_rect(fb, 0, 0, fb->width, 48, FM_PANEL);
    gmu_fill_rect(fb, 0, 47, fb->width, 2, GMU_BLUE);

    gmu_draw_text(fb, 20, 18, "GMU FILE MANAGER", GMU_WHITE, FM_PANEL);

    /* Top Toolbar Buttons */
    draw_button(fb, 200, 11, 86, 26, "OPEN", 0x002563EB);
    draw_button(fb, 294, 11, 74, 26, "UP", FM_BTN);
    draw_button(fb, 376, 11, 96, 26, "NEW DIR", FM_BTN);
    draw_button(fb, 480, 11, 96, 26, "NEW FILE", FM_BTN);
    draw_button(fb, 584, 11, 86, 26, "RENAME", FM_BTN);
    draw_button(fb, 678, 11, 86, 26, "DELETE", 0x00991B1B);
    if (fb->width > 860) {
        draw_button(fb, fb->width - 96, 11, 80, 26, "EXIT", 0x00DC2626);
    }

    /* Left Sidebar */
    gmu_fill_rect(fb, 0, 50, 155, fb->height - 50, FM_PANEL);
    gmu_draw_text(fb, 18, 72, "LOCATIONS", GMU_CYAN, FM_PANEL);
    draw_button(fb, 16, 100, 122, 26, "HOME (/)", current_dir == GMU_FS_ROOT_ID ? 0x002563EB : FM_BTN);
    draw_button(fb, 16, 134, 122, 26, "RAM STORAGE", FM_BTN);

    gmu_draw_text(fb, 18, 184, "HINT:", GMU_CYAN, FM_PANEL);
    gmu_draw_text(fb, 18, 202, "PRESS ENTER", FM_MUTED, FM_PANEL);
    gmu_draw_text(fb, 18, 216, "OR CLICK", FM_MUTED, FM_PANEL);
    gmu_draw_text(fb, 18, 230, "TWICE TO", FM_MUTED, FM_PANEL);
    gmu_draw_text(fb, 18, 244, "OPEN & EDIT", FM_MUTED, FM_PANEL);
    gmu_draw_text(fb, 18, 258, "ANY FILE", FM_MUTED, FM_PANEL);

    gmu_draw_text(fb, 180, 72,
                  directory ? directory->name : "/",
                  GMU_CYAN, FM_BG);

    gmu_draw_text(fb, 180, 102, "NAME", FM_MUTED, FM_BG);
    gmu_draw_text(fb, 470, 102, "TYPE", FM_MUTED, FM_BG);
    gmu_draw_text(fb, 570, 102, "SIZE", FM_MUTED, FM_BG);

    visible_count = gmu_fs_count(current_dir);

    if (visible_count == 0) {
        gmu_draw_text(fb, 200, 160,
                      "THIS FOLDER IS EMPTY",
                      FM_MUTED, FM_BG);
    }

    for (uint16_t i = 0; i < visible_count; i++) {
        int32_t id = get_child(current_dir, i);
        if (id < 0)
            continue;

        const gmu_fs_node_t *node = gmu_fs_get((uint16_t)id);
        if (!node)
            continue;

        uint64_t y = 125 + (uint64_t)i * 28;
        if (y + 20 >= fb->height - 35)
            break;

        uint32_t bg = (i == selected_index) ? FM_SELECTED : FM_BG;

        if (i == selected_index)
            gmu_fill_rect(fb, 170, y - 5,
                          fb->width - 185, 25, FM_SELECTED);

        gmu_draw_text(fb, 185, y,
                      node->type == GMU_FS_DIRECTORY ? "[DIR]" : "[FILE]",
                      GMU_CYAN, bg);

        gmu_draw_text(fb, 245, y, node->name, GMU_WHITE, bg);

        gmu_draw_text(fb, 470, y,
                      node->type == GMU_FS_DIRECTORY ? "FOLDER" : "FILE",
                      GMU_WHITE, bg);

        if (node->type == GMU_FS_FILE) {
            char size_text[16];
            uint32_t size = node->size;
            int pos = 10;

            size_text[11] = ' ';
            size_text[12] = 'B';
            size_text[13] = '\0';

            do {
                size_text[pos--] = (char)('0' + (size % 10));
                size /= 10;
            } while (size && pos >= 0);

            gmu_draw_text(fb, 570, y, &size_text[pos + 1],
                          GMU_WHITE, bg);
        }
    }

    gmu_fill_rect(fb, 0, fb->height - 30,
                  fb->width, 30, FM_PANEL);

    gmu_draw_text(fb, 15, fb->height - 20,
                  "ENTER: OPEN/EDIT  N: FOLDER  F: FILE  R: RENAME  D: DELETE  BKSP: UP  ESC: EXIT",
                  GMU_WHITE, FM_PANEL);
}

static void draw_name_dialog(gmu_framebuffer_t *fb,
                             const char *title,
                             const char *name,
                             const char *message) {
    uint64_t x = fb->width / 2 - 180;
    uint64_t y = fb->height / 2 - 75;

    gmu_fill_rect(fb, x, y, 360, 150, FM_PANEL);
    gmu_draw_rect(fb, x, y, 360, 150, GMU_BLUE);

    gmu_draw_text(fb, x + 18, y + 18, title,
                  GMU_WHITE, FM_PANEL);

    gmu_draw_text(fb, x + 18, y + 48, "NAME:",
                  GMU_CYAN, FM_PANEL);

    gmu_fill_rect(fb, x + 18, y + 65, 324, 22, FM_BG);
    gmu_draw_text(fb, x + 24, y + 72, name,
                  GMU_WHITE, FM_BG);

    gmu_draw_text(fb, x + 18, y + 105, message,
                  GMU_CYAN, FM_PANEL);

    gmu_draw_text(fb, x + 18, y + 128,
                  "ENTER: CREATE   ESC: CANCEL",
                  GMU_WHITE, FM_PANEL);
}

static bool allowed_filename_char(char c) {
    return (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') ||
           c == ' ' || c == '-' || c == '.' || c == '_';
}

static void create_item(gmu_framebuffer_t *fb,
                        gmu_fs_type_t type) {
    char name[GMU_FS_NAME_MAX] = {0};
    uint32_t length = 0;
    const char *title = type == GMU_FS_DIRECTORY
                      ? "CREATE FOLDER" : "CREATE FILE";
    const char *message = "LETTERS NUMBERS - . _";

    draw_name_dialog(fb, title, name, message);

    for (;;) {
        uint16_t key = gmu_keyboard_read_key();

        if (key == 0) {
            gmu_sleep_ms(10);
            continue;
        }

        if (key == GMU_KEY_ESCAPE)
            return;

        if (key == GMU_KEY_ENTER || key == '\n') {
            if (length > 0) {
                int32_t id = gmu_fs_create(current_dir, name, type);
                if (id >= 0) {
                    selected_index = gmu_fs_count(current_dir) - 1;
                    if (type == GMU_FS_FILE) {
                        gmu_editor_open_node(fb, (uint16_t)id);
                    }
                    return;
                }

                draw_name_dialog(fb, title, name,
                                 "INVALID NAME OR ALREADY EXISTS");
            }
            continue;
        }

        if (key == '\b') {
            if (length > 0) {
                name[--length] = '\0';
                draw_name_dialog(fb, title, name, message);
            }
            continue;
        }

        if (key <= 0xFF && length < GMU_FS_NAME_MAX - 1) {
            char c = (char)key;

            if (allowed_filename_char(c)) {
                name[length++] = c;
                name[length] = '\0';
                draw_name_dialog(fb, title, name, message);
            }
        }
    }
}

static void delete_selected_item(gmu_framebuffer_t *fb) {
    int32_t id = get_child(current_dir, selected_index);

    if (id < 0)
        return;

    const gmu_fs_node_t *node = gmu_fs_get((uint16_t)id);
    if (!node)
        return;

    draw_name_dialog(fb, "DELETE ITEM?", node->name,
                     "Y: DELETE   N: CANCEL");

    for (;;) {
        uint16_t key = gmu_keyboard_read_key();

        if (key == 0) {
            gmu_sleep_ms(10);
            continue;
        }

        if (key == GMU_KEY_ESCAPE || key == 'N')
            return;

        if (key == 'Y') {
            if (gmu_fs_delete((uint16_t)id)) {
                uint16_t count = gmu_fs_count(current_dir);
                if (selected_index >= count && selected_index > 0)
                    selected_index--;
            } else {
                draw_name_dialog(fb, "DELETE FAILED", node->name,
                                 "FOLDER IS NOT EMPTY");
                for (;;) {
                    key = gmu_keyboard_read_key();
                    if (key != 0)
                        break;
                    gmu_sleep_ms(10);
                }
            }
            return;
        }
    }
}

static void rename_selected_item(gmu_framebuffer_t *fb) {
    int32_t id = get_child(current_dir, selected_index);
    if (id < 0)
        return;

    const gmu_fs_node_t *node = gmu_fs_get((uint16_t)id);
    if (!node)
        return;

    char name[GMU_FS_NAME_MAX] = {0};
    uint32_t length = 0;

    while (length < GMU_FS_NAME_MAX - 1 && node->name[length]) {
        name[length] = node->name[length];
        length++;
    }

    draw_name_dialog(fb, "RENAME ITEM", name,
                     "ENTER: SAVE   ESC: CANCEL");

    for (;;) {
        uint16_t key = gmu_keyboard_read_key();

        if (key == 0) {
            gmu_sleep_ms(10);
            continue;
        }

        if (key == GMU_KEY_ESCAPE)
            return;

        if (key == GMU_KEY_ENTER || key == '\n') {
            if (length > 0) {
                if (gmu_fs_rename((uint16_t)id, name))
                    return;

                draw_name_dialog(fb, "RENAME FAILED", name,
                                 "INVALID NAME OR ALREADY EXISTS");
            }
            continue;
        }

        if (key == '\b') {
            if (length > 0) {
                name[--length] = '\0';
                draw_name_dialog(fb, "RENAME ITEM", name,
                                 "ENTER: SAVE   ESC: CANCEL");
            }
            continue;
        }

        if (key <= 0xFF && length < GMU_FS_NAME_MAX - 1) {
            char c = (char)key;

            if (allowed_filename_char(c)) {
                name[length++] = c;
                name[length] = '\0';

                draw_name_dialog(fb, "RENAME ITEM", name,
                                 "ENTER: SAVE   ESC: CANCEL");
            }
        }
    }
}

static void open_selected_item(gmu_framebuffer_t *fb) {
    int32_t id = get_child(current_dir, selected_index);
    if (id < 0)
        return;

    const gmu_fs_node_t *node = gmu_fs_get((uint16_t)id);
    if (!node)
        return;

    if (node->type == GMU_FS_DIRECTORY) {
        current_dir = (uint16_t)id;
        selected_index = 0;
    } else {
        gmu_editor_open_node(fb, (uint16_t)id);
    }
}

void gmu_file_manager_run(gmu_framebuffer_t *fb) {
    if (!fb || !fb->initialized)
        return;

    current_dir = GMU_FS_ROOT_ID;
    selected_index = 0;

    gmu_mouse_t mouse = {0};
    bool mouse_ready = gmu_mouse_init(&mouse, fb->width, fb->height);
    uint8_t prev_buttons = mouse.buttons;

    gmu_keyboard_init();
    gmu_cursor_hide(fb);
    draw_file_manager(fb);
    if (mouse_ready) {
        gmu_cursor_show(fb, mouse.x, mouse.y);
    }

    for (;;) {
        bool need_redraw = false;

        if (mouse_ready && gmu_mouse_poll(&mouse)) {
            bool clicked = (mouse.buttons & 1) && !(prev_buttons & 1);
            prev_buttons = mouse.buttons;

            gmu_cursor_hide(fb);

            if (clicked) {
                /* Toolbar buttons */
                if (mouse.y >= 11 && mouse.y <= 37) {
                    if (mouse.x >= 200 && mouse.x <= 286) {
                        open_selected_item(fb);
                        need_redraw = true;
                    } else if (mouse.x >= 294 && mouse.x <= 368) {
                        if (current_dir != GMU_FS_ROOT_ID) {
                            const gmu_fs_node_t *node = gmu_fs_get(current_dir);
                            if (node) current_dir = node->parent;
                            selected_index = 0;
                            need_redraw = true;
                        }
                    } else if (mouse.x >= 376 && mouse.x <= 472) {
                        create_item(fb, GMU_FS_DIRECTORY);
                        need_redraw = true;
                    } else if (mouse.x >= 480 && mouse.x <= 576) {
                        create_item(fb, GMU_FS_FILE);
                        need_redraw = true;
                    } else if (mouse.x >= 584 && mouse.x <= 670) {
                        rename_selected_item(fb);
                        need_redraw = true;
                    } else if (mouse.x >= 678 && mouse.x <= 764) {
                        delete_selected_item(fb);
                        need_redraw = true;
                    } else if (fb->width > 860 &&
                               mouse.x >= (int32_t)(fb->width - 96) &&
                               mouse.x <= (int32_t)(fb->width - 16)) {
                        return;
                    }
                }
                /* Sidebar HOME */
                else if (mouse.x >= 16 && mouse.x <= 138 && mouse.y >= 100 && mouse.y <= 160) {
                    current_dir = GMU_FS_ROOT_ID;
                    selected_index = 0;
                    need_redraw = true;
                }
                /* Item Rows */
                else if (mouse.x >= 170 && mouse.y >= 120 && visible_count > 0) {
                    uint16_t row = (uint16_t)((mouse.y - 120) / 28);
                    if (row < visible_count) {
                        if (row == selected_index) {
                            open_selected_item(fb);
                        } else {
                            selected_index = row;
                        }
                        need_redraw = true;
                    }
                }
            }

            if (!need_redraw) {
                gmu_cursor_show(fb, mouse.x, mouse.y);
            }
        }

        uint16_t key = gmu_keyboard_read_key();

        if (key != 0) {
            if (key == GMU_KEY_ESCAPE) {
                gmu_cursor_hide(fb);
                return;
            }

            gmu_cursor_hide(fb);

            if (key == 'N') {
                create_item(fb, GMU_FS_DIRECTORY);
            } else if (key == 'F') {
                create_item(fb, GMU_FS_FILE);
            } else if (key == 'D') {
                delete_selected_item(fb);
            } else if (key == 'R') {
                rename_selected_item(fb);
            } else if (key == GMU_KEY_UP) {
                if (selected_index > 0)
                    selected_index--;
            } else if (key == GMU_KEY_DOWN) {
                if (selected_index + 1 < visible_count)
                    selected_index++;
            } else if (key == '\b') {
                if (current_dir != GMU_FS_ROOT_ID) {
                    const gmu_fs_node_t *node = gmu_fs_get(current_dir);

                    if (node)
                        current_dir = node->parent;

                    selected_index = 0;
                }
            } else if (key == '\n' || key == GMU_KEY_ENTER) {
                open_selected_item(fb);
            }

            need_redraw = true;
        }

        if (need_redraw) {
            mouse = *gmu_mouse_get_state();
            prev_buttons = mouse.buttons;
            draw_file_manager(fb);
            if (mouse_ready) {
                gmu_cursor_show(fb, mouse.x, mouse.y);
            }
        }

        gmu_sleep_ms(10);
    }
}
