#include <stdint.h>
#include <stdbool.h>
#include <gmu/shooter.h>
#include <gmu/app.h>
#include <gmu/keyboard.h>
#include <gmu/draw.h>
#include <gmu/font.h>
#include <gmu/timer.h>
#include <gmu/speaker.h>

#define GAME_BG       0x00071220
#define GAME_PANEL    0x00132238
#define GAME_CYAN     0x0006B6D4
#define GAME_BLUE     0x003B82F6
#define GAME_RED      0x00EF4444
#define GAME_WHITE    0x00FFFFFF
#define GAME_GREEN    0x0022C55E
#define MAX_BULLETS   8
#define ENEMY_COUNT   5

typedef struct {
    int64_t x;
    int64_t y;
    bool active;
} bullet_t;

static void format_int(int val, char *out) {
    if (val <= 0) {
        out[0] = '0';
        out[1] = '\0';
        return;
    }
    char temp[12];
    int t = 0;
    while (val > 0 && t < 10) {
        temp[t++] = (char)('0' + (val % 10));
        val /= 10;
    }
    int pos = 0;
    while (t > 0) out[pos++] = temp[--t];
    out[pos] = '\0';
}

static void draw_game(gmu_framebuffer_t *fb,
                      int64_t player_x,
                      int64_t player_y,
                      bullet_t *bullets,
                      int64_t *enemy_x,
                      int64_t *enemy_y,
                      int score,
                      int lives) {
    gmu_fb_clear(fb, GAME_BG);

    gmu_fill_rect(fb, 0, 0, fb->width, 42, GAME_PANEL);
    gmu_fill_rect(fb, 0, 41, fb->width, 2, GAME_CYAN);
    gmu_draw_text(fb, 16, 16, "GMU STRIKE", GAME_CYAN, GAME_PANEL);

    gmu_draw_text(fb, 190, 16, "SCORE:", GAME_WHITE, GAME_PANEL);
    char number[12];
    format_int(score, number);
    gmu_draw_text(fb, 232, 16, number, GAME_GREEN, GAME_PANEL);

    gmu_draw_text(fb, fb->width - 120, 16, "LIVES:", GAME_WHITE, GAME_PANEL);
    if (lives >= 0) {
        char life_text[2] = {(char)('0' + (lives < 9 ? lives : 9)), '\0'};
        gmu_draw_text(fb, fb->width - 72, 16, life_text, GAME_RED, GAME_PANEL);
    }

    /* Player ship */
    gmu_fill_rect(fb, (uint64_t)(player_x - 14), (uint64_t)player_y, 28, 22, GAME_BLUE);
    gmu_fill_rect(fb, (uint64_t)(player_x - 6), (uint64_t)(player_y - 10), 12, 12, GAME_CYAN);
    gmu_fill_rect(fb, (uint64_t)(player_x - 20), (uint64_t)(player_y + 17), 40, 5, GAME_WHITE);

    /* Bullets */
    for (int i = 0; i < MAX_BULLETS; i++) {
        if (bullets[i].active)
            gmu_fill_rect(fb, (uint64_t)(bullets[i].x - 2),
                          (uint64_t)bullets[i].y, 4, 12, GAME_CYAN);
    }

    /* Enemies */
    for (int i = 0; i < ENEMY_COUNT; i++) {
        gmu_fill_rect(fb, (uint64_t)(enemy_x[i] - 13),
                      (uint64_t)enemy_y[i], 26, 20, GAME_RED);
        gmu_fill_rect(fb, (uint64_t)(enemy_x[i] - 8),
                      (uint64_t)(enemy_y[i] + 20), 16, 5, GAME_WHITE);
    }

    gmu_fill_rect(fb, 0, fb->height - 30, fb->width, 30, GAME_PANEL);
    gmu_draw_text(fb, 16, fb->height - 19,
                  "ARROWS / A-D: MOVE   SPACE / W: FIRE   ESC: EXIT",
                  GAME_WHITE, GAME_PANEL);
}

void gmu_shooter_run(gmu_framebuffer_t *fb) {
    if (!fb || !fb->initialized)
        return;

    gmu_keyboard_init();

start_screen:
    gmu_fb_clear(fb, GAME_BG);
    gmu_fill_rect(fb, fb->width / 2 - 200, fb->height / 2 - 90, 400, 180, GAME_PANEL);
    gmu_draw_rect(fb, fb->width / 2 - 200, fb->height / 2 - 90, 400, 180, GAME_CYAN);
    gmu_draw_text(fb, fb->width / 2 - 40, fb->height / 2 - 60, "GMU STRIKE", GAME_CYAN, GAME_PANEL);
    gmu_draw_text(fb, fb->width / 2 - 140, fb->height / 2 - 28, "Controls: Arrows/A-D Move | Space Fire", GAME_WHITE, GAME_PANEL);
    gmu_draw_text(fb, fb->width / 2 - 110, fb->height / 2 + 8, "PRESS ENTER OR SPACE TO START", GAME_GREEN, GAME_PANEL);
    gmu_draw_text(fb, fb->width / 2 - 75, fb->height / 2 + 36, "PRESS ESC TO RETURN", GAME_WHITE, GAME_PANEL);

    for (;;) {
        uint16_t k = gmu_keyboard_read_key();
        if (k == GMU_KEY_ESCAPE)
            return;
        if (k == GMU_KEY_ENTER || k == '\n' || k == ' ')
            break;
        gmu_sleep_ms(15);
    }

play_again:
    {
        int64_t player_x = (int64_t)(fb->width / 2);
        int64_t player_y = (int64_t)(fb->height - 75);

        int64_t enemy_x[ENEMY_COUNT];
        int64_t enemy_y[ENEMY_COUNT];
        bullet_t bullets[MAX_BULLETS] = {0};

        int score = 0;
        int lives = 3;
        int frame = 0;
        bool game_over = false;

        for (int i = 0; i < ENEMY_COUNT; i++) {
            enemy_x[i] = 80 + i * (int64_t)((fb->width - 160) / ENEMY_COUNT);
            enemy_y[i] = 65 + (i % 2) * 40;
        }

        while (!game_over) {
            uint16_t key;
            while ((key = gmu_keyboard_read_key()) != 0) {
                if (key == GMU_KEY_ESCAPE)
                    return;

                if ((key == GMU_KEY_LEFT || key == 'A') && player_x > 30)
                    player_x -= 22;

                if ((key == GMU_KEY_RIGHT || key == 'D') && player_x < (int64_t)fb->width - 30)
                    player_x += 22;

                if (key == ' ' || key == GMU_KEY_UP || key == 'W') {
                    for (int i = 0; i < MAX_BULLETS; i++) {
                        if (!bullets[i].active) {
                            bullets[i].active = true;
                            bullets[i].x = player_x;
                            bullets[i].y = player_y - 12;
                            break;
                        }
                    }
                }
            }

            for (int i = 0; i < MAX_BULLETS; i++) {
                if (bullets[i].active) {
                    bullets[i].y -= 14;
                    if (bullets[i].y < 46)
                        bullets[i].active = false;
                }
            }

            if (++frame % 3 == 0) {
                for (int i = 0; i < ENEMY_COUNT; i++) {
                    enemy_y[i] += 5;

                    if (enemy_y[i] > player_y - 18) {
                        lives--;
                        enemy_y[i] = 55;
                        enemy_x[i] = 60 + ((i * 97 + frame * 13) % (int64_t)(fb->width - 120));

                        if (lives <= 0) {
                            game_over = true;
                            break;
                        }
                    }
                }
            }

            for (int b = 0; b < MAX_BULLETS; b++) {
                if (!bullets[b].active)
                    continue;

                for (int e = 0; e < ENEMY_COUNT; e++) {
                    if (bullets[b].x >= enemy_x[e] - 16 &&
                        bullets[b].x <= enemy_x[e] + 16 &&
                        bullets[b].y >= enemy_y[e] - 4 &&
                        bullets[b].y <= enemy_y[e] + 26) {

                        bullets[b].active = false;
                        score += 10;
                        enemy_y[e] = 55;
                        enemy_x[e] = 60 + ((e * 97 + score * 7 + frame * 11) % (int64_t)(fb->width - 120));
                        break;
                    }
                }
            }

            draw_game(fb, player_x, player_y, bullets,
                      enemy_x, enemy_y, score, lives);

            gmu_sleep_ms(30);
        }

        /* Game Over Screen */
        gmu_fb_clear(fb, GAME_BG);
        gmu_fill_rect(fb, fb->width / 2 - 200, fb->height / 2 - 90, 400, 180, GAME_PANEL);
        gmu_draw_rect(fb, fb->width / 2 - 200, fb->height / 2 - 90, 400, 180, GAME_RED);

        gmu_draw_text(fb, fb->width / 2 - 36, fb->height / 2 - 58, "GAME OVER", GAME_RED, GAME_PANEL);

        char score_line[32] = "FINAL SCORE: ";
        char num[12];
        format_int(score, num);
        int sp = 13;
        for (int i = 0; num[i] && sp < 30; i++) score_line[sp++] = num[i];
        score_line[sp] = '\0';
        gmu_draw_text(fb, fb->width / 2 - 54, fb->height / 2 - 20, score_line, GAME_GREEN, GAME_PANEL);
        gmu_draw_text(fb, fb->width / 2 - 110, fb->height / 2 + 18, "PRESS ENTER TO PLAY AGAIN", GAME_CYAN, GAME_PANEL);
        gmu_draw_text(fb, fb->width / 2 - 75, fb->height / 2 + 44, "PRESS ESC FOR DESKTOP", GAME_WHITE, GAME_PANEL);

        for (;;) {
            uint16_t k = gmu_keyboard_read_key();
            if (k == GMU_KEY_ESCAPE)
                return;
            if (k == GMU_KEY_ENTER || k == '\n')
                goto play_again;
            gmu_sleep_ms(15);
        }
    }
    (void)&&start_screen;
}

void gmu_shooter_register(void) {
    extern bool gmu_app_register(const gmu_application_t *app);

    const gmu_application_t app = {
        .id = GMU_APP_SHOOTER,
        .name = "GMU STRIKE",
        .run = gmu_shooter_run
    };

    (void)gmu_app_register(&app);
}
