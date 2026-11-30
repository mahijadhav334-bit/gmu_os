#include <stdint.h>
#include <stdbool.h>
#include <gmu/cursor.h>
#include <gmu/draw.h>
#include <gmu/font.h>
#include <gmu/keyboard.h>
#include <gmu/mouse.h>
#include <gmu/timer.h>
#include <gmu/app.h>

gmu_cursor_style_t g_current_cursor_style = GMU_CURSOR_STYLE_ARROW;

/* Backing store covering [cx - CURSOR_PAD_LEFT .. cx - CURSOR_PAD_LEFT + CURSOR_W)
 * so crosshair negative offsets never smear pixels or underflow. */
#define CURSOR_PAD_LEFT 10
#define CURSOR_PAD_TOP  10
#define CURSOR_BOX_W    32
#define CURSOR_BOX_H    32

static uint32_t bg_cache[CURSOR_BOX_H][CURSOR_BOX_W];
static int32_t saved_origin_x = 0;
static int32_t saved_origin_y = 0;
static bool bg_saved = false;

static void fill_rect_clipped(gmu_framebuffer_t *fb,
                              int32_t x, int32_t y,
                              int32_t w, int32_t h,
                              uint32_t color) {
    if (!fb || !fb->initialized || w <= 0 || h <= 0)
        return;

    int32_t x0 = (x < 0) ? 0 : x;
    int32_t y0 = (y < 0) ? 0 : y;
    int32_t x1 = x + w;
    int32_t y1 = y + h;
    if (x1 > (int32_t)fb->width) x1 = (int32_t)fb->width;
    if (y1 > (int32_t)fb->height) y1 = (int32_t)fb->height;
    if (x0 >= x1 || y0 >= y1)
        return;

    gmu_fill_rect(fb, (uint64_t)x0, (uint64_t)y0,
                  (uint64_t)(x1 - x0), (uint64_t)(y1 - y0), color);
}

void gmu_cursor_set_style(gmu_cursor_style_t style) {
    if (style < GMU_CURSOR_STYLE_COUNT) {
        g_current_cursor_style = style;
    }
}

gmu_cursor_style_t gmu_cursor_get_style(void) {
    return g_current_cursor_style;
}

void gmu_cursor_render(gmu_framebuffer_t *fb, int32_t x, int32_t y) {
    switch (g_current_cursor_style) {
        case GMU_CURSOR_STYLE_ARROW:
            /* Crisp outlined arrow pointer with hotspot at (x, y) */
            fill_rect_clipped(fb, x, y, 3, 18, 0x00000000);
            fill_rect_clipped(fb, x + 1, y + 1, 2, 16, GMU_WHITE);
            fill_rect_clipped(fb, x + 3, y + 3, 3, 12, GMU_WHITE);
            fill_rect_clipped(fb, x + 6, y + 6, 3, 9, GMU_WHITE);
            fill_rect_clipped(fb, x + 9, y + 9, 3, 6, GMU_WHITE);
            fill_rect_clipped(fb, x + 6, y + 13, 4, 4, GMU_WHITE);
            break;

        case GMU_CURSOR_STYLE_SOLID_BLOCK:
            fill_rect_clipped(fb, x, y, 12, 18, 0x00F8FAFC);
            fill_rect_clipped(fb, x, y, 12, 1, 0x000284C7);
            fill_rect_clipped(fb, x, y + 17, 12, 1, 0x000284C7);
            fill_rect_clipped(fb, x, y, 1, 18, 0x000284C7);
            fill_rect_clipped(fb, x + 11, y, 1, 18, 0x000284C7);
            break;

        case GMU_CURSOR_STYLE_HALF_BLOCK:
            fill_rect_clipped(fb, x, y + 9, 12, 9, 0x0038BDF8);
            fill_rect_clipped(fb, x, y + 9, 12, 1, 0x000369A1);
            fill_rect_clipped(fb, x, y + 17, 12, 1, 0x000369A1);
            fill_rect_clipped(fb, x, y + 9, 1, 9, 0x000369A1);
            fill_rect_clipped(fb, x + 11, y + 9, 1, 9, 0x000369A1);
            break;

        case GMU_CURSOR_STYLE_CROSSHAIR:
            fill_rect_clipped(fb, x - 8, y, 17, 2, GMU_WHITE);
            fill_rect_clipped(fb, x, y - 8, 2, 17, GMU_WHITE);
            fill_rect_clipped(fb, x, y, 2, 2, 0x00EF4444);
            break;

        case GMU_CURSOR_STYLE_HIDDEN:
        default:
            break;
    }
}

void gmu_cursor_hide(gmu_framebuffer_t *fb) {
    if (!bg_saved || !fb || !fb->initialized)
        return;

    for (int32_t py = 0; py < CURSOR_BOX_H; py++) {
        int32_t sy = saved_origin_y + py;
        if (sy < 0 || sy >= (int32_t)fb->height)
            continue;

        volatile uint32_t *row =
            (volatile uint32_t *)((uintptr_t)fb->address + (uint64_t)sy * fb->pitch);

        for (int32_t px = 0; px < CURSOR_BOX_W; px++) {
            int32_t sx = saved_origin_x + px;
            if (sx >= 0 && sx < (int32_t)fb->width) {
                row[sx] = bg_cache[py][px];
            }
        }
    }
    bg_saved = false;
}

void gmu_cursor_show(gmu_framebuffer_t *fb, int32_t x, int32_t y) {
    if (!fb || !fb->initialized)
        return;

    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= (int32_t)fb->width) x = (int32_t)fb->width - 1;
    if (y >= (int32_t)fb->height) y = (int32_t)fb->height - 1;

    saved_origin_x = x - CURSOR_PAD_LEFT;
    saved_origin_y = y - CURSOR_PAD_TOP;

    for (int32_t py = 0; py < CURSOR_BOX_H; py++) {
        int32_t sy = saved_origin_y + py;
        for (int32_t px = 0; px < CURSOR_BOX_W; px++) {
            int32_t sx = saved_origin_x + px;
            bg_cache[py][px] = 0;
            if (sx >= 0 && sy >= 0 && sx < (int32_t)fb->width && sy < (int32_t)fb->height) {
                volatile uint32_t *row =
                    (volatile uint32_t *)((uintptr_t)fb->address + (uint64_t)sy * fb->pitch);
                bg_cache[py][px] = row[sx];
            }
        }
    }

    bg_saved = true;
    gmu_cursor_render(fb, x, y);
}

static const char *style_names[] = {
    "1. Normal Arrow Pointer (Windows Default)",
    "2. Solid Full-Block Cursor [BLOCK]",
    "3. Half-Height Block Cursor [HALF]",
    "4. Crosshair Precision Pointer (+)",
    "5. Hidden / Stealth Pointer (Click 1-4 to restore)"
};

static char test_buf[48] = "TEST CURSOR HERE...";
static uint32_t test_len = 19;

static void draw_cursor_coords(gmu_framebuffer_t *fb, const gmu_mouse_t *mouse) {
    uint64_t w = fb->width;
    uint64_t box_w = (w > 820) ? 760 : w - 40;
    uint64_t box_x = (w - box_w) / 2;
    uint64_t test_y = 62 + 245;

    char coords[64];
    int pos = 0;
    const char *p_lbl = "Pointer Pos: X=";
    while (*p_lbl) coords[pos++] = *p_lbl++;
    int32_t mx = mouse ? mouse->x : 0;
    int32_t my = mouse ? mouse->y : 0;
    char num[12]; int np = 0;
    int32_t v = mx;
    if (v < 0) v = 0;
    if (v == 0) num[np++] = '0';
    else { while (v > 0 && np < 10) { num[np++] = (char)('0' + (v % 10)); v /= 10; } }
    while (np > 0) coords[pos++] = num[--np];
    const char *y_lbl = "  Y=";
    while (*y_lbl) coords[pos++] = *y_lbl++;
    v = my; np = 0;
    if (v < 0) v = 0;
    if (v == 0) num[np++] = '0';
    else { while (v > 0 && np < 10) { num[np++] = (char)('0' + (v % 10)); v /= 10; } }
    while (np > 0) coords[pos++] = num[--np];
    coords[pos] = '\0';

    gmu_fill_rect(fb, box_x + 45, test_y + 88, 280, 14, 0x000F172A);
    gmu_draw_text(fb, box_x + 45, test_y + 90, coords, 0x0094A3B8, 0x000F172A);
}

static void draw_cursor_app_ui(gmu_framebuffer_t *fb, const gmu_mouse_t *mouse) {
    uint64_t w = fb->width;
    uint64_t h = fb->height;

    gmu_fb_clear(fb, 0x000F172A);

    /* Header */
    gmu_fill_rect(fb, 0, 0, w, 44, 0x001E293B);
    gmu_fill_rect(fb, 0, 42, w, 2, GMU_BLUE);
    gmu_draw_text(fb, 20, 16, "GMU OS 64 | CURSOR & MOUSE PROPERTIES (CURSOR.BIN PARITY)", GMU_WHITE, 0x001E293B);

    /* Top-right Back button */
    uint64_t exit_x = (w > 120) ? w - 110 : 20;
    gmu_fill_rect(fb, exit_x, 8, 90, 28, 0x00DC2626);
    gmu_draw_rect(fb, exit_x, 8, 90, 28, GMU_WHITE);
    gmu_draw_text(fb, exit_x + 12, 18, "[ESC] EXIT", GMU_WHITE, 0x00DC2626);

    /* Main Box */
    uint64_t box_w = (w > 820) ? 760 : w - 40;
    uint64_t box_x = (w - box_w) / 2;
    uint64_t box_y = 62;

    gmu_fill_rect(fb, box_x, box_y, box_w, 450, 0x001E293B);
    gmu_draw_rect(fb, box_x, box_y, box_w, 450, GMU_BLUE);

    gmu_draw_text(fb, box_x + 30, box_y + 22, "SELECT CURSOR STYLE :", 0x0038BDF8, 0x001E293B);

    /* Options */
    for (int i = 0; i < 5; i++) {
        uint64_t opt_y = box_y + 52 + i * 36;
        bool is_selected = ((int)g_current_cursor_style == i);

        gmu_fill_rect(fb, box_x + 30, opt_y, box_w - 60, 28, is_selected ? 0x002563EB : 0x00334155);
        gmu_draw_rect(fb, box_x + 30, opt_y, box_w - 60, 28, is_selected ? GMU_WHITE : 0x00475569);

        gmu_draw_text(fb, box_x + 45, opt_y + 10, is_selected ? "[*]" : "[ ]", is_selected ? GMU_WHITE : 0x0094A3B8, is_selected ? 0x002563EB : 0x00334155);
        gmu_draw_text(fb, box_x + 75, opt_y + 10, style_names[i], GMU_WHITE, is_selected ? 0x002563EB : 0x00334155);
    }

    /* Live Interactive Test Box */
    uint64_t test_y = box_y + 245;
    gmu_fill_rect(fb, box_x + 30, test_y, box_w - 60, 118, 0x000F172A);
    gmu_draw_rect(fb, box_x + 30, test_y, box_w - 60, 118, 0x0038BDF8);

    gmu_draw_text(fb, box_x + 45, test_y + 14, "LIVE INTERACTIVE TEST AREA :", 0x0038BDF8, 0x000F172A);
    gmu_draw_text(fb, box_x + 45, test_y + 34, "Move mouse (or use Arrow keys) to move pointer; type below to test text cursor.", GMU_WHITE, 0x000F172A);

    /* Typing Pad */
    gmu_fill_rect(fb, box_x + 45, test_y + 54, box_w - 90, 24, 0x001E293B);
    gmu_draw_rect(fb, box_x + 45, test_y + 54, box_w - 90, 24, 0x00475569);
    gmu_draw_text(fb, box_x + 54, test_y + 62, test_buf, GMU_GREEN, 0x001E293B);
    gmu_draw_char(fb, box_x + 54 + test_len * 6, test_y + 62, '_', GMU_WHITE, 0x001E293B);

    draw_cursor_coords(fb, mouse);

    /* Instructions & Student Badge */
    gmu_draw_text(fb, box_x + 30, box_y + 382, "Keys: [1-5] Style | [Space] Cycle | [Arrows] Move Pointer | [Esc] Exit", GMU_CYAN, 0x001E293B);
    gmu_draw_text(fb, box_x + 30, box_y + 406, "QEMU Tip: Click inside QEMU window to lock mouse (Ctrl+Alt+G unlocks)", 0x0094A3B8, 0x001E293B);

    /* Footer */
    gmu_fill_rect(fb, 0, h - 36, w, 36, 0x000F172A);
    gmu_fill_rect(fb, 0, h - 36, w, 2, GMU_PURPLE);
    gmu_draw_text(fb, 20, h - 22, "Student: Mahi Jadhav | USN: U25E01CC022 | Section: CSE-CC | [Esc] Return to Desktop", GMU_WHITE, 0x000F172A);
}

void gmu_cursor_options_run(gmu_framebuffer_t *fb) {
    gmu_mouse_t mouse = {0};
    bool mouse_ready = gmu_mouse_init(&mouse, fb->width, fb->height);
    uint8_t prev_buttons = mouse.buttons;

    gmu_keyboard_init();
    gmu_cursor_hide(fb);
    draw_cursor_app_ui(fb, &mouse);

    if (mouse_ready) {
        gmu_cursor_show(fb, mouse.x, mouse.y);
    }

    for (;;) {
        bool need_redraw = false;

        if (mouse_ready && gmu_mouse_poll(&mouse)) {
            bool clicked = (mouse.buttons & 1) && !(prev_buttons & 1);
            prev_buttons = mouse.buttons;

            if (clicked) {
                uint64_t exit_x = (fb->width > 120) ? fb->width - 110 : 20;
                if (mouse.x >= (int32_t)exit_x && mouse.x <= (int32_t)(exit_x + 90) &&
                    mouse.y >= 8 && mouse.y <= 36) {
                    gmu_cursor_hide(fb);
                    break;
                }

                uint64_t box_w = (fb->width > 820) ? 760 : fb->width - 40;
                uint64_t box_x = (fb->width - box_w) / 2;
                uint64_t box_y = 62;

                for (int i = 0; i < 5; i++) {
                    uint64_t opt_y = box_y + 52 + i * 36;
                    if (mouse.x >= (int32_t)(box_x + 30) && mouse.x <= (int32_t)(box_x + box_w - 30) &&
                        mouse.y >= (int32_t)opt_y && mouse.y <= (int32_t)(opt_y + 28)) {
                        g_current_cursor_style = (gmu_cursor_style_t)i;
                        need_redraw = true;
                        break;
                    }
                }
            }

            gmu_cursor_hide(fb);
            if (!need_redraw) {
                draw_cursor_coords(fb, &mouse);
                gmu_cursor_show(fb, mouse.x, mouse.y);
            }
        }

        uint16_t key = gmu_keyboard_read_key();
        if (key == GMU_KEY_ESCAPE) {
            gmu_cursor_hide(fb);
            break;
        } else if (key >= '1' && key <= '5') {
            g_current_cursor_style = (gmu_cursor_style_t)(key - '1');
            need_redraw = true;
        } else if (key == ' ') {
            g_current_cursor_style = (gmu_cursor_style_t)((g_current_cursor_style + 1) % 5);
            need_redraw = true;
        } else if (key == GMU_KEY_LEFT) {
            gmu_mouse_t *st = gmu_mouse_get_state();
            st->x = (st->x > 16) ? st->x - 16 : 0;
            mouse = *st;
            need_redraw = true;
        } else if (key == GMU_KEY_RIGHT) {
            gmu_mouse_t *st = gmu_mouse_get_state();
            st->x = (st->x + 16 < (int32_t)fb->width) ? st->x + 16 : (int32_t)fb->width - 1;
            mouse = *st;
            need_redraw = true;
        } else if (key == GMU_KEY_UP) {
            gmu_mouse_t *st = gmu_mouse_get_state();
            st->y = (st->y > 16) ? st->y - 16 : 0;
            mouse = *st;
            need_redraw = true;
        } else if (key == GMU_KEY_DOWN) {
            gmu_mouse_t *st = gmu_mouse_get_state();
            st->y = (st->y + 16 < (int32_t)fb->height) ? st->y + 16 : (int32_t)fb->height - 1;
            mouse = *st;
            need_redraw = true;
        } else if (key == '\b') {
            if (test_len > 0) {
                test_buf[--test_len] = '\0';
                need_redraw = true;
            }
        } else if (key >= 'A' && key <= 'Z' && test_len < sizeof(test_buf) - 1) {
            test_buf[test_len++] = (char)key;
            test_buf[test_len] = '\0';
            need_redraw = true;
        }

        if (need_redraw) {
            gmu_cursor_hide(fb);
            draw_cursor_app_ui(fb, &mouse);
            if (mouse_ready) {
                gmu_cursor_show(fb, mouse.x, mouse.y);
            }
        }

        gmu_sleep_ms(10);
    }
}

void gmu_cursor_options_register(void) {
    const gmu_application_t app = {
        .id = GMU_APP_CURSOR,
        .name = "Cursor Options",
        .run = gmu_cursor_options_run
    };
    (void)gmu_app_register(&app);
}
