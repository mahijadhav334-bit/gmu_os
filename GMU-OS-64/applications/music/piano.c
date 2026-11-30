#include <stdint.h>
#include <stdbool.h>
#include <gmu/piano.h>
#include <gmu/speaker.h>
#include <gmu/draw.h>
#include <gmu/font.h>
#include <gmu/keyboard.h>
#include <gmu/mouse.h>
#include <gmu/cursor.h>
#include <gmu/timer.h>
#include <gmu/app.h>

#define PIANO_BG         0x001B263B
#define PIANO_WHITE_KEY  0x00FFFFFF
#define PIANO_BLACK_KEY  0x001E293B
#define PIANO_KEY_BORDER 0x000F172A
#define PIANO_HIGHLIGHT  0x0038BDF8
#define PIANO_BLACK_HL   0x000284C7
#define PIANO_STATUS_BG  0x000F172A

typedef struct {
    const char *name;
    const char *solfege;
    uint32_t freq;
    uint16_t divisor;
    char key_char1;
    char key_char2;
    bool is_black;
} note_def_t;

static const note_def_t notes[] = {
    {"C4",  "Do",   261, 4560, '1', 'Z', false},
    {"C#4", "Do#",  277, 4304, 'S', 0,   true},
    {"D4",  "Re",   293, 4063, '2', 'X', false},
    {"D#4", "Re#",  311, 3834, 'D', 0,   true},
    {"E4",  "Mi",   329, 3619, '3', 'C', false},
    {"F4",  "Fa",   349, 3416, '4', 'V', false},
    {"F#4", "Fa#",  370, 3224, 'G', 0,   true},
    {"G4",  "Sol",  392, 3043, '5', 'B', false},
    {"G#4", "Sol#", 415, 2873, 'H', 0,   true},
    {"A4",  "La",   440, 2712, '6', 'N', false},
    {"A#4", "La#",  466, 2560, 'J', 0,   true},
    {"B4",  "Ti",   493, 2416, '7', 'M', false},
    {"C5",  "Do",   523, 2280, '8', ',', false},
};

#define NOTE_COUNT 13

static const int white_indices[] = {0, 2, 4, 5, 7, 9, 11, 12};
static const struct { int note_idx; int white_slot; } black_slots[] = {
    {1, 1}, {3, 2}, {6, 4}, {8, 5}, {10, 6}
};

/* Beethoven Ode to Joy melody divisors */
static const uint16_t ode_to_joy[] = {
    3619, 3619, 3416, 3043, 3043, 3416, 3619, 4063,
    4560, 4560, 4063, 3619, 3619, 4063, 4063, 0
};

static int active_note = -1;

static void draw_piano_ui(gmu_framebuffer_t *fb) {
    uint64_t w = fb->width;
    uint64_t h = fb->height;

    gmu_fb_clear(fb, PIANO_BG);

    /* Top Title Bar */
    gmu_fill_rect(fb, 0, 0, w, 44, 0x000F172A);
    gmu_fill_rect(fb, 0, 42, w, 2, GMU_BLUE);
    gmu_draw_text(fb, 20, 16, "GM UNIVERSITY - GMU OS 64 | PC SPEAKER MUSIC SYNTHESIZER", GMU_WHITE, 0x000F172A);

    uint64_t exit_x = (w > 110) ? w - 98 : 400;
    gmu_fill_rect(fb, exit_x, 8, 84, 28, 0x00DC2626);
    gmu_draw_rect(fb, exit_x, 8, 84, 28, GMU_WHITE);
    gmu_draw_text(fb, exit_x + 10, 18, "[ESC] EXIT", GMU_WHITE, 0x00DC2626);

    /* Subtitle Banner + Action Buttons */
    gmu_fill_rect(fb, 40, 60, w - 80, 40, 0x001E293B);
    gmu_draw_text(fb, 60, 74, "Keys: [1-8]/[Z-M] White  |  [S,D,G,H,J] Black  |  Click keys or buttons:", GMU_CYAN, 0x001E293B);

    uint64_t kb_x = (w > 800) ? (w - 720) / 2 : 40;
    uint64_t kb_y = 130;
    uint64_t white_w = 88;
    uint64_t white_h = 240;
    uint64_t black_w = 52;
    uint64_t black_h = 150;

    for (int i = 0; i < 8; i++) {
        uint64_t x = kb_x + (uint64_t)i * white_w;
        int note_idx = white_indices[i];
        bool is_hl = (active_note == note_idx);

        gmu_fill_rect(fb, x, kb_y, white_w - 2, white_h, is_hl ? PIANO_HIGHLIGHT : PIANO_WHITE_KEY);
        gmu_draw_rect(fb, x, kb_y, white_w - 2, white_h, PIANO_KEY_BORDER);

        char label_key[8];
        label_key[0] = '[';
        label_key[1] = notes[note_idx].key_char1;
        label_key[2] = ']';
        label_key[3] = '\0';
        gmu_draw_text(fb, x + 28, kb_y + white_h - 40, label_key, 0x00334155, is_hl ? PIANO_HIGHLIGHT : PIANO_WHITE_KEY);
        gmu_draw_text(fb, x + 32, kb_y + white_h - 22, notes[note_idx].name, 0x000F172A, is_hl ? PIANO_HIGHLIGHT : PIANO_WHITE_KEY);
    }

    for (int i = 0; i < 5; i++) {
        uint64_t x = kb_x + (uint64_t)black_slots[i].white_slot * white_w - (black_w / 2) - 1;
        int note_idx = black_slots[i].note_idx;
        bool is_hl = (active_note == note_idx);

        gmu_fill_rect(fb, x, kb_y, black_w, black_h, is_hl ? PIANO_BLACK_HL : PIANO_BLACK_KEY);
        gmu_draw_rect(fb, x, kb_y, black_w, black_h, 0x00000000);

        char label[8];
        label[0] = notes[note_idx].key_char1;
        label[1] = '\0';
        gmu_draw_text(fb, x + 22, kb_y + black_h - 32, label, GMU_WHITE, is_hl ? PIANO_BLACK_HL : PIANO_BLACK_KEY);
    }

    /* Status & Clickable Controls Box */
    uint64_t stat_y = kb_y + white_h + 24;
    gmu_fill_rect(fb, kb_x, stat_y, 8 * white_w - 2, 74, PIANO_STATUS_BG);
    gmu_draw_rect(fb, kb_x, stat_y, 8 * white_w - 2, 74, GMU_BLUE);

    if (active_note >= 0 && active_note < NOTE_COUNT) {
        gmu_draw_text(fb, kb_x + 24, stat_y + 18, "PLAYING NOTE:", GMU_CYAN, PIANO_STATUS_BG);
        gmu_draw_text(fb, kb_x + 120, stat_y + 18, notes[active_note].name, GMU_WHITE, PIANO_STATUS_BG);
        gmu_draw_text(fb, kb_x + 165, stat_y + 18, notes[active_note].solfege, GMU_GREEN, PIANO_STATUS_BG);

        char freq_str[32];
        uint32_t f = notes[active_note].freq;
        freq_str[0] = 'F'; freq_str[1] = 'r'; freq_str[2] = 'e'; freq_str[3] = 'q'; freq_str[4] = ':'; freq_str[5] = ' ';
        freq_str[6] = (char)('0' + (f / 100));
        freq_str[7] = (char)('0' + ((f / 10) % 10));
        freq_str[8] = (char)('0' + (f % 10));
        freq_str[9] = ' '; freq_str[10] = 'H'; freq_str[11] = 'z'; freq_str[12] = '\0';
        gmu_draw_text(fb, kb_x + 220, stat_y + 18, freq_str, GMU_WHITE, PIANO_STATUS_BG);

        gmu_draw_text(fb, kb_x + 24, stat_y + 44, "STATUS: PC Speaker Active (Press [Space] or Mute)", GMU_GREEN, PIANO_STATUS_BG);
    } else {
        gmu_draw_text(fb, kb_x + 24, stat_y + 18, "PLAYING NOTE: None", GMU_WHITE, PIANO_STATUS_BG);
        gmu_draw_text(fb, kb_x + 24, stat_y + 44, "STATUS: [ PC SPEAKER SILENT / MUTED ]", 0x0094A3B8, PIANO_STATUS_BG);
    }

    uint64_t btn_y = stat_y + 20;
    uint64_t btn_demo_x = kb_x + 8 * white_w - 250;
    uint64_t btn_mute_x = kb_x + 8 * white_w - 122;

    gmu_fill_rect(fb, btn_demo_x, btn_y, 118, 32, 0x002563EB);
    gmu_draw_rect(fb, btn_demo_x, btn_y, 118, 32, GMU_WHITE);
    gmu_draw_text(fb, btn_demo_x + 10, btn_y + 12, "[P] DEMO SONG", GMU_WHITE, 0x002563EB);

    gmu_fill_rect(fb, btn_mute_x, btn_y, 108, 32, 0x00475569);
    gmu_draw_rect(fb, btn_mute_x, btn_y, 108, 32, GMU_WHITE);
    gmu_draw_text(fb, btn_mute_x + 10, btn_y + 12, "[SPACE] MUTE", GMU_WHITE, 0x00475569);

    /* Bottom Footer Bar */
    gmu_fill_rect(fb, 0, h - 36, w, 36, 0x000F172A);
    gmu_fill_rect(fb, 0, h - 36, w, 2, GMU_PURPLE);
    gmu_draw_text(fb, 20, h - 22, "Student: Mahi Jadhav | USN: U25E01CC022 | Section: CSE-CC | [Esc] Return to Desktop", GMU_WHITE, 0x000F172A);
}

static void play_note_by_index(gmu_framebuffer_t *fb, const gmu_mouse_t *mouse, bool mouse_ready, int idx) {
    gmu_cursor_hide(fb);
    if (idx < 0 || idx >= NOTE_COUNT) {
        gmu_speaker_off();
        active_note = -1;
    } else {
        active_note = idx;
        gmu_speaker_tone_div(notes[idx].divisor);
    }
    draw_piano_ui(fb);
    if (mouse_ready && mouse) {
        gmu_cursor_show(fb, mouse->x, mouse->y);
    }
}

static void play_demo(gmu_framebuffer_t *fb, const gmu_mouse_t *mouse, bool mouse_ready) {
    for (int i = 0; ode_to_joy[i] != 0; i++) {
        uint16_t div = ode_to_joy[i];
        active_note = -1;
        for (int j = 0; j < NOTE_COUNT; j++) {
            if (notes[j].divisor == div) {
                active_note = j;
                break;
            }
        }
        gmu_speaker_tone_div(div);
        gmu_cursor_hide(fb);
        draw_piano_ui(fb);
        if (mouse_ready && mouse) gmu_cursor_show(fb, mouse->x, mouse->y);
        gmu_sleep_ms(220);

        gmu_speaker_off();
        active_note = -1;
        gmu_cursor_hide(fb);
        draw_piano_ui(fb);
        if (mouse_ready && mouse) gmu_cursor_show(fb, mouse->x, mouse->y);
        gmu_sleep_ms(60);

        if (gmu_keyboard_read_key() != 0) break;
    }
    gmu_speaker_off();
    active_note = -1;
    gmu_cursor_hide(fb);
    draw_piano_ui(fb);
    if (mouse_ready && mouse) gmu_cursor_show(fb, mouse->x, mouse->y);
}

void gmu_piano_run(gmu_framebuffer_t *fb) {
    gmu_mouse_t mouse = {0};
    bool mouse_ready = gmu_mouse_init(&mouse, fb->width, fb->height);
    uint8_t prev_buttons = mouse.buttons;

    gmu_keyboard_init();
    active_note = -1;
    gmu_cursor_hide(fb);
    draw_piano_ui(fb);
    if (mouse_ready) {
        gmu_cursor_show(fb, mouse.x, mouse.y);
    }

    for (;;) {
        if (mouse_ready && gmu_mouse_poll(&mouse)) {
            bool clicked = (mouse.buttons & 1) && !(prev_buttons & 1);
            prev_buttons = mouse.buttons;

            gmu_cursor_hide(fb);

            if (clicked) {
                uint64_t w = fb->width;
                uint64_t exit_x = (w > 110) ? w - 98 : 400;
                uint64_t kb_x = (w > 800) ? (w - 720) / 2 : 40;
                uint64_t kb_y = 130;
                uint64_t white_w = 88;
                uint64_t white_h = 240;
                uint64_t black_w = 52;
                uint64_t black_h = 150;
                uint64_t stat_y = kb_y + white_h + 24;
                uint64_t btn_y = stat_y + 20;
                uint64_t btn_demo_x = kb_x + 8 * white_w - 250;
                uint64_t btn_mute_x = kb_x + 8 * white_w - 122;

                if (mouse.x >= (int32_t)exit_x && mouse.x <= (int32_t)(exit_x + 84) &&
                    mouse.y >= 8 && mouse.y <= 36) {
                    gmu_speaker_off();
                    return;
                }

                if (mouse.y >= (int32_t)btn_y && mouse.y <= (int32_t)(btn_y + 32)) {
                    if (mouse.x >= (int32_t)btn_demo_x && mouse.x <= (int32_t)(btn_demo_x + 118)) {
                        play_demo(fb, &mouse, mouse_ready);
                        continue;
                    }
                    if (mouse.x >= (int32_t)btn_mute_x && mouse.x <= (int32_t)(btn_mute_x + 108)) {
                        play_note_by_index(fb, &mouse, mouse_ready, -1);
                        continue;
                    }
                }

                int hit_note = -1;
                /* Check black keys first because they overlap white keys */
                for (int i = 0; i < 5; i++) {
                    uint64_t bx = kb_x + (uint64_t)black_slots[i].white_slot * white_w - (black_w / 2) - 1;
                    if (mouse.x >= (int32_t)bx && mouse.x <= (int32_t)(bx + black_w) &&
                        mouse.y >= (int32_t)kb_y && mouse.y <= (int32_t)(kb_y + black_h)) {
                        hit_note = black_slots[i].note_idx;
                        break;
                    }
                }
                if (hit_note < 0) {
                    for (int i = 0; i < 8; i++) {
                        uint64_t wx = kb_x + (uint64_t)i * white_w;
                        if (mouse.x >= (int32_t)wx && mouse.x < (int32_t)(wx + white_w - 2) &&
                            mouse.y >= (int32_t)kb_y && mouse.y <= (int32_t)(kb_y + white_h)) {
                            hit_note = white_indices[i];
                            break;
                        }
                    }
                }
                if (hit_note >= 0) {
                    play_note_by_index(fb, &mouse, mouse_ready, hit_note);
                    continue;
                }
            }

            gmu_cursor_show(fb, mouse.x, mouse.y);
        }

        uint16_t key = gmu_keyboard_read_key();

        if (key == GMU_KEY_ESCAPE) {
            gmu_cursor_hide(fb);
            gmu_speaker_off();
            break;
        }

        if (key == ' ') {
            play_note_by_index(fb, &mouse, mouse_ready, -1);
            continue;
        }

        if (key == 'P' || key == 'p') {
            play_demo(fb, &mouse, mouse_ready);
            continue;
        }

        if (key != 0 && key <= 0xFF) {
            char c = (char)key;
            if (c >= 'a' && c <= 'z') c = (char)(c - 32);

            int target_note = -1;
            for (int i = 0; i < NOTE_COUNT; i++) {
                if (notes[i].key_char1 == c || (notes[i].key_char2 != 0 && notes[i].key_char2 == c)) {
                    target_note = i;
                    break;
                }
            }

            if (target_note >= 0) {
                play_note_by_index(fb, &mouse, mouse_ready, target_note);
            }
        }

        gmu_sleep_ms(10);
    }
}

void gmu_piano_register(void) {
    const gmu_application_t app = {
        .id = GMU_APP_PIANO,
        .name = "Piano Synthesizer",
        .run = gmu_piano_run
    };
    (void)gmu_app_register(&app);
}
