#include "dancers.h"

#include <citro2d.h>
#include <math.h>

#define DANCER_COUNT     3
#define DANCER_SIZE      34.0f
#define DANCER_GAP       14.0f
#define DANCER_GROUND_Y  200.0f
#define DANCER_START_X   235.0f  /* spans 235..365 */
#define DANCE_PERIOD_MS  480.0f

static float dance_phase_ms = 0.0f;

void dancers_update(float dt_ms, uint32_t streak, bool sad) {
    if (sad || streak == 0u) return;

    float tempo = streak >= 25u ? 1.65f : streak >= 10u ? 1.30f : 1.0f;
    /* Accumulate so tempo steps do not jump; wrap to keep float precision */
    dance_phase_ms = fmodf(dance_phase_ms + dt_ms * tempo, DANCE_PERIOD_MS);
}

void dancers_draw(uint32_t streak, bool sad) {
    const u32 dance_colors[DANCER_COUNT] = {
        C2D_Color32(0x38, 0xE5, 0xB8, 0xFF), /* mint */
        C2D_Color32(0xFF, 0xD1, 0x66, 0xFF), /* gold */
        C2D_Color32(0x4C, 0xD4, 0xFF, 0xFF), /* cyan */
    };
    const u32 idle_color = C2D_Color32(0x8D, 0xA2, 0xB5, 0xFF);
    const u32 sad_color  = C2D_Color32(0x55, 0x63, 0x73, 0xFF);

    for (int i = 0; i < DANCER_COUNT; i++) {
        float x = DANCER_START_X + i * (DANCER_SIZE + DANCER_GAP);
        float h = DANCER_SIZE;
        float hop = 0.0f;
        u32 color = idle_color;

        if (sad) {
            h = DANCER_SIZE * 0.45f;
            color = sad_color;
        } else if (streak > 0u) {
            float angle = (dance_phase_ms + i * 210.0f) / DANCE_PERIOD_MS * 2.0f * (float)M_PI;
            float wave = sinf(angle);
            if (wave > 0.0f) hop = wave * 24.0f;
            color = dance_colors[i];
        }

        C2D_DrawRectSolid(x, DANCER_GROUND_Y - h - hop, 0.5f, DANCER_SIZE, h, color);
    }
}
