#ifndef GMU_SPEAKER_H
#define GMU_SPEAKER_H

#include <stdint.h>
#include <stdbool.h>

void gmu_speaker_tone(uint32_t frequency_hz);
void gmu_speaker_tone_div(uint16_t divisor);
void gmu_speaker_off(void);
void gmu_speaker_beep(uint32_t frequency_hz, uint32_t duration_ms);

#endif
