#include <stdint.h>
#include <gmu/speaker.h>
#include <gmu/timer.h>

static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" :: "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

void gmu_speaker_tone_div(uint16_t divisor) {
    if (divisor == 0) return;

    /* Set 8254 PIT channel 2 to Mode 3 (Square wave) */
    outb(0x43, 0xB6);
    outb(0x42, (uint8_t)(divisor & 0xFF));
    outb(0x42, (uint8_t)(divisor >> 8));

    /* Turn on PC speaker bit 0 (timer 2 gate) and bit 1 (speaker data) */
    uint8_t state = inb(0x61);
    if ((state & 0x03) != 0x03) {
        outb(0x61, state | 0x03);
    }
}

void gmu_speaker_tone(uint32_t frequency_hz) {
    if (frequency_hz == 0) {
        gmu_speaker_off();
        return;
    }
    uint16_t divisor = (uint16_t)(1193182UL / frequency_hz);
    gmu_speaker_tone_div(divisor);
}

void gmu_speaker_off(void) {
    uint8_t state = inb(0x61);
    outb(0x61, state & 0xFC);
}

void gmu_speaker_beep(uint32_t frequency_hz, uint32_t duration_ms) {
    gmu_speaker_tone(frequency_hz);
    gmu_sleep_ms(duration_ms);
    gmu_speaker_off();
}
