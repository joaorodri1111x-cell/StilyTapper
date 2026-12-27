#include "dancers.h"

#include <citro2d.h>
#include <math.h>

#define DANCER_COUNT     3
#define DANCER_GAP       52.0f
#define DANCER_START_X   249.0f
#define DANCER_GROUND_Y  207.0f
#define DANCE_PERIOD_MS  480.0f

static float dance_phase_ms;

static void draw_mascot(float cx, float cy, float hop, int face, bool sad) {
    const u32 outline = C2D_Color32(5, 39, 91, 255);
    const u32 blue[DANCER_COUNT] = {
        C2D_Color32(72, 179, 255, 255),
        C2D_Color32(84, 204, 255, 255),
        C2D_Color32(88, 158, 255, 255),
    };
    const u32 skin = blue[face];
    const u32 ink = C2D_Color32(12, 39, 83, 255);
    const u32 white = C2D_Color32(248, 255, 255, 255);
    const float z = 0.5f;

    C2D_DrawCircleSolid(cx, DANCER_GROUND_Y + 2.0f, z, 17.0f,
                        C2D_Color32(0, 7, 24, 95));
    C2D_DrawCircleSolid(cx - 8.0f, cy + 14.0f, z, 4.0f, outline);
    C2D_DrawCircleSolid(cx + 8.0f, cy + 14.0f, z, 4.0f, outline);
    C2D_DrawCircleSolid(cx - 17.0f, cy + 1.0f, z, 5.0f, outline);
    C2D_DrawCircleSolid(cx + 17.0f, cy + 1.0f, z, 5.0f, outline);
    C2D_DrawCircleSolid(cx - 8.0f, cy + 14.0f, z, 2.5f, skin);
    C2D_DrawCircleSolid(cx + 8.0f, cy + 14.0f, z, 2.5f, skin);
    C2D_DrawCircleSolid(cx - 17.0f, cy + 1.0f, z, 3.2f, skin);
    C2D_DrawCircleSolid(cx + 17.0f, cy + 1.0f, z, 3.2f, skin);
    C2D_DrawCircleSolid(cx, cy, z, 18.5f, outline);
    C2D_DrawCircleSolid(cx, cy - 1.0f, z, 16.0f, skin);
    C2D_DrawCircleSolid(cx - 6.0f, cy - 9.0f, z, 4.0f,
                        C2D_Color32(205, 244, 255, 190));

    C2D_DrawCircleSolid(cx - 6.0f, cy - 2.0f, z, 3.8f, white);
    C2D_DrawCircleSolid(cx - 5.0f, cy - 1.0f, z, 1.8f, ink);
    if (face == 1) {
        C2D_DrawRectSolid(cx + 3.0f, cy - 2.0f, z, 8.0f, 2.4f, ink);
    } else {
        C2D_DrawCircleSolid(cx + 6.0f, cy - 2.0f, z, 3.8f, white);
        C2D_DrawCircleSolid(cx + 7.0f, cy - 1.0f, z, 1.8f, ink);
    }

    if (face == 2) {
        C2D_DrawCircleSolid(cx, cy + 7.0f, z, sad ? 4.5f : 4.0f, ink);
        if (!sad)
            C2D_DrawCircleSolid(cx, cy + 5.3f, z, 2.1f, skin);
    } else if (sad) {
        C2D_DrawTriangle(cx - 5.0f, cy + 9.0f, ink,
                         cx + 5.0f, cy + 9.0f, ink,
                         cx, cy + 4.0f, ink, z);
    } else {
        C2D_DrawTriangle(cx - 6.0f, cy + 5.0f, ink,
                         cx + 6.0f, cy + 5.0f, ink,
                         cx, cy + 11.0f, ink, z);
        C2D_DrawRectSolid(cx - 3.0f, cy + 5.0f, z, 6.0f, 1.7f, white);
    }

    C2D_DrawCircleSolid(cx - 10.0f, cy + 5.0f, z, 2.0f,
                        C2D_Color32(255, 153, 190, 155));
    C2D_DrawCircleSolid(cx + 10.0f, cy + 5.0f, z, 2.0f,
                        C2D_Color32(255, 153, 190, 155));
}

void dancers_update(float dt_ms, uint32_t streak, bool sad) {
    if (sad || streak == 0u) return;

    float tempo = streak >= 25u ? 1.65f : streak >= 10u ? 1.30f : 1.0f;
    dance_phase_ms = fmodf(dance_phase_ms + dt_ms * tempo, DANCE_PERIOD_MS);
}

void dancers_draw(uint32_t streak, bool sad) {
    for (int i = 0; i < DANCER_COUNT; i++) {
        float cx = DANCER_START_X + i * DANCER_GAP;
        float hop = 0.0f;

        if (!sad && streak > 0u) {
            float angle = (dance_phase_ms + i * 210.0f) /
                          DANCE_PERIOD_MS * 2.0f * (float)M_PI;
            float wave = sinf(angle);
            if (wave > 0.0f) hop = wave * 24.0f;
        }

        draw_mascot(cx, DANCER_GROUND_Y - 17.0f - hop, hop, i, sad);
    }
}
