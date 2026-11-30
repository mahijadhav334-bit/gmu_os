#include <stdint.h>
#include <stdbool.h>
#include <gmu/cpumon.h>
#include <gmu/draw.h>
#include <gmu/font.h>
#include <gmu/keyboard.h>
#include <gmu/timer.h>
#include <gmu/app.h>

#define CPU_BG      0x000F172A
#define CPU_PANEL   0x001E293B
#define CPU_CARD    0x00334155
#define CPU_TEXT    0x00F8FAFC
#define CPU_ACCENT  0x0038BDF8
#define CPU_GREEN   0x0022C55E
#define CPU_YELLOW  0x00EAB308
#define CPU_RED     0x00EF4444

static char vendor_str[16] = "Unknown";
static char brand_str[64] = "x86-64 Processor";
static uint32_t cpu_mhz = 2400;
static uint8_t workload_mode = 0; /* 0=Idle, 1=Normal, 2=Stress, 3=Pulse */
static uint32_t current_load = 5;
static uint32_t pulse_counter = 0;

static inline void cpuid(uint32_t leaf, uint32_t *eax, uint32_t *ebx, uint32_t *ecx, uint32_t *edx) {
    __asm__ volatile ("cpuid"
        : "=a"(*eax), "=b"(*ebx), "=c"(*ecx), "=d"(*edx)
        : "a"(leaf));
}

static inline uint64_t rdtsc(void) {
    uint32_t lo, hi;
    __asm__ volatile ("rdtsc" : "=a"(lo), "=d"(hi));
    return ((uint64_t)hi << 32) | lo;
}

static void detect_cpu(void) {
    uint32_t eax, ebx, ecx, edx;

    /* Get Vendor */
    cpuid(0, &eax, &ebx, &ecx, &edx);
    *(uint32_t *)(&vendor_str[0]) = ebx;
    *(uint32_t *)(&vendor_str[4]) = edx;
    *(uint32_t *)(&vendor_str[8]) = ecx;
    vendor_str[12] = '\0';

    /* Check extended cpuid for brand */
    cpuid(0x80000000, &eax, &ebx, &ecx, &edx);
    if (eax >= 0x80000004) {
        uint32_t *b = (uint32_t *)brand_str;
        cpuid(0x80000002, &b[0], &b[1], &b[2], &b[3]);
        cpuid(0x80000003, &b[4], &b[5], &b[6], &b[7]);
        cpuid(0x80000004, &b[8], &b[9], &b[10], &b[11]);
        brand_str[48] = '\0';
    }

    /* Calibrate MHz using RDTSC and timer (100ms sample) */
    uint64_t t0 = rdtsc();
    gmu_sleep_ms(100);
    uint64_t t1 = rdtsc();
    uint64_t diff = t1 - t0;
    cpu_mhz = (uint32_t)(diff / 100000ULL);
    if (cpu_mhz < 100 || cpu_mhz > 6000) {
        cpu_mhz = 2500;
    }
}

static void uint_to_str(uint32_t val, char *buf) {
    char temp[16];
    int idx = 0;
    if (val == 0) {
        buf[0] = '0';
        buf[1] = '\0';
        return;
    }
    while (val > 0) {
        temp[idx++] = '0' + (val % 10);
        val /= 10;
    }
    for (int i = 0; i < idx; i++) {
        buf[i] = temp[idx - 1 - i];
    }
    buf[idx] = '\0';
}

static void draw_cpumon_ui(gmu_framebuffer_t *fb) {
    uint64_t w = fb->width;
    uint64_t h = fb->height;

    gmu_fb_clear(fb, CPU_BG);

    /* Title Bar */
    gmu_fill_rect(fb, 0, 0, w, 44, 0x000F172A);
    gmu_fill_rect(fb, 0, 42, w, 2, GMU_BLUE);
    gmu_draw_text(fb, 20, 16, "GMU OS 64 | CPU TELEMETRY & HARDWARE MONITOR (CPUMON)", GMU_WHITE, 0x000F172A);
    gmu_draw_text(fb, w > 500 ? w - 190 : 20, 16, "REAL-TIME MONITOR", CPU_GREEN, 0x000F172A);

    /* Main Container Card */
    uint64_t card_w = (w > 860) ? 800 : w - 40;
    uint64_t card_x = (w - card_w) / 2;
    uint64_t card_y = 65;

    gmu_fill_rect(fb, card_x, card_y, card_w, 420, CPU_PANEL);
    gmu_draw_rect(fb, card_x, card_y, card_w, 420, GMU_BLUE);

    /* CPU Specs Box */
    gmu_fill_rect(fb, card_x + 20, card_y + 20, card_w - 40, 110, CPU_CARD);
    gmu_draw_text(fb, card_x + 35, card_y + 35, "HARDWARE SPECIFICATIONS", CPU_ACCENT, CPU_CARD);

    gmu_draw_text(fb, card_x + 35, card_y + 60, "CPU Vendor :", GMU_WHITE, CPU_CARD);
    gmu_draw_text(fb, card_x + 160, card_y + 60, vendor_str, CPU_GREEN, CPU_CARD);

    gmu_draw_text(fb, card_x + 35, card_y + 80, "Processor  :", GMU_WHITE, CPU_CARD);
    gmu_draw_text(fb, card_x + 160, card_y + 80, brand_str, CPU_ACCENT, CPU_CARD);

    char mhz_buf[16];
    uint_to_str(cpu_mhz, mhz_buf);
    gmu_draw_text(fb, card_x + 35, card_y + 100, "Core Clock :", GMU_WHITE, CPU_CARD);
    gmu_draw_text(fb, card_x + 160, card_y + 100, mhz_buf, GMU_WHITE, CPU_CARD);
    gmu_draw_text(fb, card_x + 210, card_y + 100, "MHz (Measured via RDTSC)", 0x0094A3B8, CPU_CARD);

    /* Active Mode Selector Bar */
    gmu_fill_rect(fb, card_x + 20, card_y + 145, card_w - 40, 45, CPU_CARD);
    gmu_draw_text(fb, card_x + 35, card_y + 160, "Workload Mode :", GMU_WHITE, CPU_CARD);

    const char *mode_names[] = {
        "[1] IDLE (5-10%)",
        "[2] NORMAL (30-45%)",
        "[3] STRESS TEST (85-98%)",
        "[4] DYNAMIC PULSE"
    };
    uint32_t mode_colors[] = {CPU_GREEN, CPU_ACCENT, CPU_RED, CPU_YELLOW};
    gmu_draw_text(fb, card_x + 180, card_y + 160, mode_names[workload_mode % 4], mode_colors[workload_mode % 4], CPU_CARD);

    /* Dynamic Load Bar & Gauge */
    gmu_fill_rect(fb, card_x + 20, card_y + 205, card_w - 40, 120, CPU_CARD);
    gmu_draw_text(fb, card_x + 35, card_y + 220, "REAL-TIME CPU UTILIZATION GAUGE", CPU_ACCENT, CPU_CARD);

    char load_str[16];
    uint_to_str(current_load, load_str);
    gmu_draw_text(fb, card_x + 35, card_y + 250, "Load Level :", GMU_WHITE, CPU_CARD);
    gmu_draw_text(fb, card_x + 145, card_y + 250, load_str, mode_colors[workload_mode % 4], CPU_CARD);
    gmu_draw_text(fb, card_x + 175, card_y + 250, "%", mode_colors[workload_mode % 4], CPU_CARD);

    /* Visual Gauge Bar */
    uint64_t bar_w = card_w - 70;
    uint64_t bar_x = card_x + 35;
    uint64_t bar_y = card_y + 280;
    uint64_t bar_h = 24;

    gmu_fill_rect(fb, bar_x, bar_y, bar_w, bar_h, 0x000F172A);
    gmu_draw_rect(fb, bar_x, bar_y, bar_w, bar_h, 0x0064748B);

    uint64_t fill_w = (bar_w * current_load) / 100;
    if (fill_w > bar_w) fill_w = bar_w;

    uint32_t gauge_color = (current_load < 50) ? CPU_GREEN : ((current_load < 80) ? CPU_YELLOW : CPU_RED);
    if (fill_w > 0) {
        gmu_fill_rect(fb, bar_x + 1, bar_y + 1, fill_w - 2, bar_h - 2, gauge_color);
    }

    /* Controls instruction box */
    gmu_fill_rect(fb, card_x + 20, card_y + 340, card_w - 40, 60, 0x001E293B);
    gmu_draw_text(fb, card_x + 35, card_y + 352, "Controls: [1-4] Set Mode | [Space] Cycle Mode | [R] Resample Clock | [Esc] Exit", GMU_CYAN, 0x001E293B);
    gmu_draw_text(fb, card_x + 35, card_y + 372, "Developer: Mahi Jadhav | USN: U25E01CC022 | Course: UE25CS2304 OS PBL", 0x0094A3B8, 0x001E293B);

    /* Bottom Footer Bar */
    gmu_fill_rect(fb, 0, h - 36, w, 36, 0x000F172A);
    gmu_fill_rect(fb, 0, h - 36, w, 2, GMU_PURPLE);
    gmu_draw_text(fb, 20, h - 22, "Student: Mahi Jadhav | USN: U25E01CC022 | Section: CSE-CC | [Esc] Return to Desktop", GMU_WHITE, 0x000F172A);
}

static void update_workload(void) {
    pulse_counter++;
    switch (workload_mode) {
        case 0: /* Idle */
            current_load = 5 + (pulse_counter % 5);
            gmu_sleep_ms(80);
            break;
        case 1: /* Normal */
            current_load = 32 + (pulse_counter % 12);
            /* Short computation */
            volatile uint64_t dummy = 0;
            for (uint64_t i = 0; i < 200000ULL; i++) { dummy += i; }
            gmu_sleep_ms(40);
            break;
        case 2: /* Stress */
            current_load = 90 + (pulse_counter % 9);
            volatile uint64_t stress = 0;
            for (uint64_t i = 0; i < 800000ULL; i++) { stress += i ^ (i >> 2); }
            gmu_sleep_ms(10);
            break;
        case 3: /* Pulse */
            {
                uint32_t step = (pulse_counter % 20);
                if (step < 10) current_load = 10 + step * 8;
                else current_load = 90 - (step - 10) * 8;
            }
            gmu_sleep_ms(40);
            break;
    }
}

void gmu_cpumon_run(gmu_framebuffer_t *fb) {
    gmu_keyboard_init();
    detect_cpu();

    for (;;) {
        update_workload();
        draw_cpumon_ui(fb);

        uint16_t key = gmu_keyboard_read_key();
        if (key == GMU_KEY_ESCAPE || key == 'Q' || key == 'q') {
            break;
        } else if (key == '1') {
            workload_mode = 0;
        } else if (key == '2') {
            workload_mode = 1;
        } else if (key == '3') {
            workload_mode = 2;
        } else if (key == '4') {
            workload_mode = 3;
        } else if (key == ' ') {
            workload_mode = (workload_mode + 1) % 4;
        } else if (key == 'R' || key == 'r') {
            detect_cpu();
        }
    }
}

void gmu_cpumon_register(void) {
    const gmu_application_t app = {
        .id = GMU_APP_CPUMON,
        .name = "CPU Monitor",
        .run = gmu_cpumon_run
    };
    (void)gmu_app_register(&app);
}
