#include <stdint.h>
#include <stdbool.h>
#include <gmu/editor.h>
#include <gmu/fs.h>
#include <gmu/draw.h>
#include <gmu/font.h>
#include <gmu/keyboard.h>
#include <gmu/mouse.h>
#include <gmu/cursor.h>
#include <gmu/timer.h>
#include <gmu/app.h>
#include <gmu/string.h>

#define ED_BG      0x000F172A
#define ED_PANEL   0x001E293B
#define ED_PAPER   0x00131C31
#define ED_TEXT    0x00F8FAFC
#define ED_MUTED   0x0094A3B8
#define ED_ACCENT  0x0038BDF8

static char ed_buf[GMU_FS_FILE_MAX_SIZE];
static uint32_t ed_len = 0;
static uint32_t ed_cursor = 0;
static bool ed_dirty = false;
static uint16_t ed_node_id = 0;
static char ed_status[64] = "Ready - Type text and press [Ctrl+S / F2] to save";

static void set_status(const char *msg) {
    uint32_t i = 0;
    while (msg[i] && i < sizeof(ed_status) - 1) {
        ed_status[i] = msg[i];
        i++;
    }
    ed_status[i] = '\0';
}

static uint16_t find_default_notes_file(void) {
    for (uint16_t i = 1; i < GMU_FS_MAX_NODES; i++) {
        const gmu_fs_node_t *node = gmu_fs_get(i);
        if (node && node->used && node->parent == GMU_FS_ROOT_ID &&
            node->type == GMU_FS_FILE && strcmp(node->name, "NOTES.TXT") == 0) {
            return i;
        }
    }
    int32_t created = gmu_fs_create(GMU_FS_ROOT_ID, "NOTES.TXT", GMU_FS_FILE);
    if (created > 0) {
        static const char starter[] =
            "GMU OS 64 Notes\nType anything here and press Ctrl+S or F2 to save!";
        gmu_fs_write((uint16_t)created, starter, sizeof(starter) - 1);
        return (uint16_t)created;
    }
    return 0;
}

static void save_current_file(void) {
    if (ed_node_id > 0) {
        if (gmu_fs_write(ed_node_id, ed_buf, ed_len)) {
            ed_dirty = false;
            set_status("SAVED TO RAM FILESYSTEM!");
            return;
        }
    }
    set_status("ERROR: COULD NOT SAVE FILE");
}

static void draw_editor(gmu_framebuffer_t *fb) {
    uint64_t w = fb->width;
    uint64_t h = fb->height;

    const gmu_fs_node_t *node = (ed_node_id > 0) ? gmu_fs_get(ed_node_id) : 0;
    const char *fname = (node && node->name[0]) ? node->name : "UNTITLED.TXT";

    gmu_fb_clear(fb, ED_BG);

    /* Top Title & Toolbar */
    gmu_fill_rect(fb, 0, 0, w, 46, ED_PANEL);
    gmu_fill_rect(fb, 0, 44, w, 2, GMU_BLUE);

    char title[80];
    int tp = 0;
    const char *pfx = "GMU TEXT EDITOR | FILE: ";
    while (*pfx) title[tp++] = *pfx++;
    for (int i = 0; fname[i] && tp < 64; i++) title[tp++] = fname[i];
    if (ed_dirty && tp < 74) {
        const char *m = " [MODIFIED]";
        while (*m && tp < 78) title[tp++] = *m++;
    }
    title[tp] = '\0';
    gmu_draw_text(fb, 18, 17, title, GMU_WHITE, ED_PANEL);

    /* Toolbar Buttons (Right) */
    uint64_t btn_exit_x = (w > 110) ? w - 98 : 320;
    uint64_t btn_clr_x = (btn_exit_x > 100) ? btn_exit_x - 94 : btn_exit_x;
    uint64_t btn_save_x = (btn_clr_x > 100) ? btn_clr_x - 104 : btn_clr_x;

    gmu_fill_rect(fb, btn_save_x, 9, 94, 28, 0x0016A34A);
    gmu_draw_rect(fb, btn_save_x, 9, 94, 28, GMU_WHITE);
    gmu_draw_text(fb, btn_save_x + 12, 19, "[F2] SAVE", GMU_WHITE, 0x0016A34A);

    gmu_fill_rect(fb, btn_clr_x, 9, 84, 28, 0x00475569);
    gmu_draw_rect(fb, btn_clr_x, 9, 84, 28, GMU_WHITE);
    gmu_draw_text(fb, btn_clr_x + 16, 19, "CLEAR", GMU_WHITE, 0x00475569);

    gmu_fill_rect(fb, btn_exit_x, 9, 82, 28, 0x00DC2626);
    gmu_draw_rect(fb, btn_exit_x, 9, 82, 28, GMU_WHITE);
    gmu_draw_text(fb, btn_exit_x + 10, 19, "[ESC] EXIT", GMU_WHITE, 0x00DC2626);

    /* Document Canvas */
    uint64_t doc_x = 24;
    uint64_t doc_y = 60;
    uint64_t doc_w = (w > 48) ? w - 48 : w;
    uint64_t doc_h = (h > 116) ? h - 116 : 200;

    gmu_fill_rect(fb, doc_x, doc_y, doc_w, doc_h, ED_PAPER);
    gmu_draw_rect(fb, doc_x, doc_y, doc_w, doc_h, 0x00334155);

    /* Render Text & Cursor */
    uint64_t tx0 = doc_x + 16;
    uint64_t ty0 = doc_y + 14;
    uint64_t tx = tx0;
    uint64_t ty = ty0;
    uint64_t max_tx = doc_x + doc_w - 20;
    uint64_t max_ty = doc_y + doc_h - 16;

    for (uint32_t i = 0; i <= ed_len; i++) {
        if (i == ed_cursor && ty <= max_ty) {
            gmu_fill_rect(fb, tx, ty - 1, 2, 10, ED_ACCENT);
        }
        if (i == ed_len) break;

        char ch = ed_buf[i];
        if (ch == '\r') continue;
        if (ch == '\n') {
            tx = tx0;
            ty += 14;
            continue;
        }
        if (tx + 6 > max_tx) {
            tx = tx0;
            ty += 14;
        }
        if (ty > max_ty) break;

        gmu_draw_char(fb, tx, ty, ch, ED_TEXT, ED_PAPER);
        tx += 6;
    }

    /* Footer Bar */
    gmu_fill_rect(fb, 0, h - 40, w, 40, ED_PANEL);
    gmu_fill_rect(fb, 0, h - 40, w, 2, GMU_PURPLE);
    gmu_draw_text(fb, 18, h - 25, ed_status, ED_ACCENT, ED_PANEL);

    char info[40];
    int ip = 0;
    const char *sz_lbl = "BYTES: ";
    while (*sz_lbl) info[ip++] = *sz_lbl++;
    char num[12]; int np = 0;
    uint32_t v = ed_len;
    if (v == 0) num[np++] = '0';
    else { while (v > 0 && np < 10) { num[np++] = (char)('0' + (v % 10)); v /= 10; } }
    while (np > 0) info[ip++] = num[--np];
    info[ip] = '\0';
    gmu_draw_text(fb, w > 180 ? w - 160 : 20, h - 25, info, GMU_WHITE, ED_PANEL);
}

void gmu_editor_open_node(gmu_framebuffer_t *fb, uint16_t node_id) {
    if (!fb || !fb->initialized)
        return;

    ed_node_id = node_id;
    ed_len = 0;
    ed_cursor = 0;
    ed_dirty = false;
    memset(ed_buf, 0, sizeof(ed_buf));

    const gmu_fs_node_t *node = gmu_fs_get(ed_node_id);
    if (node && node->type == GMU_FS_FILE) {
        ed_len = gmu_fs_read(ed_node_id, ed_buf, 0, GMU_FS_FILE_MAX_SIZE - 1);
        ed_buf[ed_len] = '\0';
        ed_cursor = ed_len;
        set_status("Opened file - Type to edit | Ctrl+S or F2 to save | Esc to exit");
    } else {
        set_status("Empty document - Type text and press Ctrl+S or F2 to save");
    }

    gmu_mouse_t mouse = {0};
    bool mouse_ready = gmu_mouse_init(&mouse, fb->width, fb->height);
    uint8_t prev_buttons = mouse.buttons;

    gmu_keyboard_init();
    gmu_cursor_hide(fb);
    draw_editor(fb);
    if (mouse_ready) {
        gmu_cursor_show(fb, mouse.x, mouse.y);
    }

    for (;;) {
        bool need_redraw = false;

        if (mouse_ready && gmu_mouse_poll(&mouse)) {
            bool clicked = (mouse.buttons & 1) && !(prev_buttons & 1);
            prev_buttons = mouse.buttons;

            gmu_cursor_hide(fb);

            if (clicked && mouse.y >= 9 && mouse.y <= 37) {
                uint64_t w = fb->width;
                uint64_t btn_exit_x = (w > 110) ? w - 98 : 320;
                uint64_t btn_clr_x = (btn_exit_x > 100) ? btn_exit_x - 94 : btn_exit_x;
                uint64_t btn_save_x = (btn_clr_x > 100) ? btn_clr_x - 104 : btn_clr_x;

                if (mouse.x >= (int32_t)btn_save_x && mouse.x <= (int32_t)(btn_save_x + 94)) {
                    save_current_file();
                    need_redraw = true;
                } else if (mouse.x >= (int32_t)btn_clr_x && mouse.x <= (int32_t)(btn_clr_x + 84)) {
                    ed_len = 0;
                    ed_cursor = 0;
                    ed_buf[0] = '\0';
                    ed_dirty = true;
                    set_status("Buffer cleared (Press F2 to save)");
                    need_redraw = true;
                } else if (mouse.x >= (int32_t)btn_exit_x && mouse.x <= (int32_t)(btn_exit_x + 82)) {
                    break;
                }
            }

            if (!need_redraw) {
                gmu_cursor_show(fb, mouse.x, mouse.y);
            }
        }

        uint16_t ev;
        while ((ev = gmu_keyboard_read_text_event()) != 0) {
            if (ev == GMU_KEY_ESCAPE) {
                gmu_cursor_hide(fb);
                return;
            } else if (ev == GMU_KEY_F2 || ev == GMU_KEY_CTRL_S) {
                save_current_file();
                need_redraw = true;
            } else if (ev == GMU_KEY_LEFT) {
                if (ed_cursor > 0) ed_cursor--;
                need_redraw = true;
            } else if (ev == GMU_KEY_RIGHT) {
                if (ed_cursor < ed_len) ed_cursor++;
                need_redraw = true;
            } else if (ev == GMU_KEY_UP) {
                if (ed_cursor > 0) {
                    uint32_t col = 0;
                    uint32_t p = ed_cursor;
                    while (p > 0 && ed_buf[p - 1] != '\n') { p--; col++; }
                    if (p > 0) {
                        uint32_t prev_end = p - 1;
                        uint32_t prev_start = prev_end;
                        while (prev_start > 0 && ed_buf[prev_start - 1] != '\n') prev_start--;
                        uint32_t prev_len = prev_end - prev_start;
                        ed_cursor = prev_start + (col < prev_len ? col : prev_len);
                    }
                    need_redraw = true;
                }
            } else if (ev == GMU_KEY_DOWN) {
                uint32_t col = 0;
                uint32_t p = ed_cursor;
                while (p > 0 && ed_buf[p - 1] != '\n') { p--; col++; }
                uint32_t next_start = ed_cursor;
                while (next_start < ed_len && ed_buf[next_start] != '\n') next_start++;
                if (next_start < ed_len) {
                    next_start++;
                    uint32_t next_end = next_start;
                    while (next_end < ed_len && ed_buf[next_end] != '\n') next_end++;
                    uint32_t next_len = next_end - next_start;
                    ed_cursor = next_start + (col < next_len ? col : next_len);
                    need_redraw = true;
                }
            } else if (ev == '\b') {
                if (ed_cursor > 0) {
                    for (uint32_t i = ed_cursor - 1; i < ed_len; i++) {
                        ed_buf[i] = ed_buf[i + 1];
                    }
                    ed_cursor--;
                    ed_len--;
                    ed_dirty = true;
                    need_redraw = true;
                }
            } else if (ev == GMU_KEY_ENTER || ev == '\n') {
                if (ed_len < GMU_FS_FILE_MAX_SIZE - 2) {
                    for (uint32_t i = ed_len + 1; i > ed_cursor; i--) {
                        ed_buf[i] = ed_buf[i - 1];
                    }
                    ed_buf[ed_cursor++] = '\n';
                    ed_len++;
                    ed_dirty = true;
                    need_redraw = true;
                }
            } else if (ev == GMU_KEY_TAB) {
                for (int s = 0; s < 4 && ed_len < GMU_FS_FILE_MAX_SIZE - 2; s++) {
                    for (uint32_t i = ed_len + 1; i > ed_cursor; i--) {
                        ed_buf[i] = ed_buf[i - 1];
                    }
                    ed_buf[ed_cursor++] = ' ';
                    ed_len++;
                    ed_dirty = true;
                }
                need_redraw = true;
            } else if (ev >= 32 && ev <= 126 && ed_len < GMU_FS_FILE_MAX_SIZE - 2) {
                for (uint32_t i = ed_len + 1; i > ed_cursor; i--) {
                    ed_buf[i] = ed_buf[i - 1];
                }
                ed_buf[ed_cursor++] = (char)ev;
                ed_len++;
                ed_dirty = true;
                need_redraw = true;
            }
        }

        if (need_redraw) {
            gmu_cursor_hide(fb);
            draw_editor(fb);
            if (mouse_ready) {
                gmu_cursor_show(fb, mouse.x, mouse.y);
            }
        }

        gmu_sleep_ms(10);
    }
}

void gmu_editor_run(gmu_framebuffer_t *fb) {
    uint16_t id = find_default_notes_file();
    gmu_editor_open_node(fb, id);
}

void gmu_editor_register(void) {
    const gmu_application_t app = {
        .id = GMU_APP_EDITOR,
        .name = "Text Editor",
        .run = gmu_editor_run
    };
    (void)gmu_app_register(&app);
}
