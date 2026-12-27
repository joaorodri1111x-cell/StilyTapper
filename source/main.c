#include <3ds.h>
#include <citro2d.h>
#include <inttypes.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "dancers.h"
#include "menu.h"
#include "sfx.h"

#define BOT_W 320
#define BOT_H 240

#define SAVE_DIR_3DS "sdmc:/3ds"
#define SAVE_DIR_APP "sdmc:/3ds/StilyTapper"
#define SAVE_PATH    "sdmc:/3ds/StilyTapper/best.bin"

#define SAVE_MAGIC   0x50415443u /* "CTAP" in little-endian */
#define SAVE_VERSION 1u

#define HIT_PADDING_PX 4.0f
#define SPAWN_MARGIN_PX 10.0f
#define MIN_DIST_PX 60.0f
#define MAX_SPAWN_TRIES 20
#define MISS_FLASH_MS 500.0f

typedef enum { DIFF_EASY = 0, DIFF_NORMAL, DIFF_HARD, DIFF_COUNT } Difficulty;

typedef struct {
    const char *name;
    float radius;
    float lifetime_ms;
    float post_hit_delay_ms;
} DifficultySpec;

static const DifficultySpec DIFF_SPECS[DIFF_COUNT] = {
    { "Easy",   28.0f, 2000.0f, 300.0f },
    { "Normal", 22.0f, 1400.0f, 200.0f },
    { "Hard",   16.0f,  900.0f, 100.0f },
};

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t best[DIFF_COUNT];
} SaveData;

typedef struct {
    float x, y, age_ms;
    bool active;
} CircleState;

static double now_ms(void) {
    return (double)svcGetSystemTick() / (double)CPU_TICKS_PER_MSEC;
}

static void load_best(uint32_t best[DIFF_COUNT], uint32_t saved[DIFF_COUNT]) {
    memset(best, 0, sizeof(uint32_t) * DIFF_COUNT);
    memset(saved, 0, sizeof(uint32_t) * DIFF_COUNT);

    FILE *f = fopen(SAVE_PATH, "rb");
    if (!f) return;

    SaveData data;
    size_t n = fread(&data, 1, sizeof(data), f);
    bool too_long = fgetc(f) != EOF;
    fclose(f);

    if (n == sizeof(data) && !too_long &&
        data.magic == SAVE_MAGIC && data.version == SAVE_VERSION) {
        memcpy(best, data.best, sizeof(data.best));
        memcpy(saved, data.best, sizeof(data.best));
    }
}

static void save_best_if_changed(const uint32_t best[DIFF_COUNT], uint32_t saved[DIFF_COUNT]) {
    SaveData data = { SAVE_MAGIC, SAVE_VERSION, {0} };
    if (memcmp(best, saved, sizeof(data.best)) == 0) return;
    memcpy(data.best, best, sizeof(data.best));

    mkdir(SAVE_DIR_3DS, 0777);
    mkdir(SAVE_DIR_APP, 0777);
    FILE *f = fopen(SAVE_PATH, "wb");
    if (!f) return;

    bool ok = fwrite(&data, 1, sizeof(data), f) == sizeof(data);
    if (fclose(f) != 0) ok = false;
    if (ok) memcpy(saved, best, sizeof(data.best));
}

static float rand_range(float min_v, float max_v) {
    if (max_v <= min_v) return min_v;
    float t = (float)rand() / ((float)RAND_MAX + 1.0f);
    return min_v + t * (max_v - min_v);
}

static void spawn_circle(CircleState *circle, Difficulty diff, bool has_prev, float prev_x, float prev_y) {
    float r = DIFF_SPECS[diff].radius;
    float min_x = r + SPAWN_MARGIN_PX;
    float max_x = (float)BOT_W - SPAWN_MARGIN_PX - r;
    float min_y = r + SPAWN_MARGIN_PX;
    float max_y = (float)BOT_H - SPAWN_MARGIN_PX - r;

    float best_x = rand_range(min_x, max_x);
    float best_y = rand_range(min_y, max_y);
    float best_dist_sq = -1.0f;

    if (has_prev) {
        for (int i = 0; i < MAX_SPAWN_TRIES; i++) {
            float cx = rand_range(min_x, max_x);
            float cy = rand_range(min_y, max_y);
            float dx = cx - prev_x, dy = cy - prev_y;
            float dist_sq = dx * dx + dy * dy;
            if (dist_sq > best_dist_sq) {
                best_dist_sq = dist_sq;
                best_x = cx;
                best_y = cy;
            }
            if (dist_sq >= MIN_DIST_PX * MIN_DIST_PX) break;
        }
    }

    circle->x = best_x;
    circle->y = best_y;
    circle->age_ms = 0.0f;
    circle->active = true;
}

static void draw_ring_outline(float cx, float cy, float radius, float thickness, u32 color) {
    const int segments = 48;
    float outer = radius + thickness * 0.5f;
    float inner = radius - thickness * 0.5f;

    for (int i = 0; i < segments; i++) {
        float a0 = 2.0f * (float)M_PI * i / segments;
        float a1 = 2.0f * (float)M_PI * (i + 1) / segments;
        float c0 = cosf(a0), s0 = sinf(a0), c1 = cosf(a1), s1 = sinf(a1);

        C2D_DrawTriangle(cx + c0 * outer, cy + s0 * outer, color,
                         cx + c1 * outer, cy + s1 * outer, color,
                         cx + c1 * inner, cy + s1 * inner, color, 0.5f);
        C2D_DrawTriangle(cx + c0 * outer, cy + s0 * outer, color,
                         cx + c1 * inner, cy + s1 * inner, color,
                         cx + c0 * inner, cy + s0 * inner, color, 0.5f);
    }
}

static void draw_text(C2D_TextBuf buf, const char *s, float x, float y, float scale, u32 color) {
    C2D_Text txt;
    C2D_TextParse(&txt, buf, s);
    C2D_TextOptimize(&txt);
    C2D_DrawText(&txt, C2D_WithColor, x, y, 0.5f, scale, scale, color);
}

static void rounded_panel(float x, float y, float w, float h, float radius, u32 col) {
    C2D_DrawRectSolid(x + radius, y, 0.4f, w - radius * 2.0f, h, col);
    C2D_DrawRectSolid(x, y + radius, 0.4f, w, h - radius * 2.0f, col);
    C2D_DrawCircleSolid(x + radius, y + radius, 0.4f, radius, col);
    C2D_DrawCircleSolid(x + w - radius, y + radius, 0.4f, radius, col);
    C2D_DrawCircleSolid(x + radius, y + h - radius, 0.4f, radius, col);
    C2D_DrawCircleSolid(x + w - radius, y + h - radius, 0.4f, radius, col);
}

int main(void) {
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();
    sfx_init();

    srand((unsigned int)svcGetSystemTick());

    C3D_RenderTarget *top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget *bot = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    C2D_TextBuf text_buf = C2D_TextBufNew(4096);

    Difficulty diff = DIFF_NORMAL;
    uint32_t streak = 0;
    uint32_t best[DIFF_COUNT];
    uint32_t saved_best[DIFF_COUNT];
    load_best(best, saved_best);

    bool paused = false;
    bool sad = false;
    float miss_flash_ms = 0.0f;
    float post_hit_delay_ms = 0.0f;

    CircleState circle = {0};
    spawn_circle(&circle, diff, false, 0.0f, 0.0f);

    u32 clr_bg_top = C2D_Color32(0x08, 0x1B, 0x2D, 0xFF);
    u32 clr_bg_bot = C2D_Color32(0x08, 0x21, 0x34, 0xFF);
    u32 clr_white  = C2D_Color32(0xF4, 0xF8, 0xFF, 0xFF);
    u32 clr_accent = C2D_Color32(0x4C, 0xD4, 0xFF, 0xFF);
    u32 clr_ring   = C2D_Color32(0xFF, 0xD1, 0x66, 0xFF);
    u32 clr_miss   = C2D_Color32(0xFF, 0x4D, 0x6D, 0xFF);
    u32 clr_pause  = C2D_Color32(0xFF, 0xBE, 0x0B, 0xFF);

    romfsInit();
    bool vertical = false;
    int choice = DIFF_NORMAL;
    bool running = menu_run(top, bot, text_buf, &choice, &vertical);
    diff = (Difficulty)choice;
    spawn_circle(&circle, diff, false, 0.0f, 0.0f);

    double last_ms = now_ms();

    while (running && aptMainLoop()) {
        double cur_ms = now_ms();
        float dt_ms = (float)(cur_ms - last_ms);
        last_ms = cur_ms;
        if (dt_ms > 250.0f) dt_ms = 250.0f;

        hidScanInput();
        u32 kDown = hidKeysDown();

        if (kDown & KEY_SELECT) { /* back to the menu */
            save_best_if_changed(best, saved_best);
            choice = diff;
            if (!menu_run(top, bot, text_buf, &choice, &vertical)) break;
            diff = (Difficulty)choice;
            streak = 0; sad = false; paused = false;
            miss_flash_ms = post_hit_delay_ms = 0.0f;
            spawn_circle(&circle, diff, false, 0.0f, 0.0f);
            last_ms = now_ms();
            continue;
        }

        if (kDown & (KEY_L | KEY_R)) {
            sfx_play(SFX_UI);
            diff = (kDown & KEY_R)
                ? (Difficulty)((diff + 1) % DIFF_COUNT)
                : (Difficulty)((diff + DIFF_COUNT - 1) % DIFF_COUNT);
            streak = 0;
            sad = false;
            miss_flash_ms = 0.0f;
            post_hit_delay_ms = 0.0f;
            spawn_circle(&circle, diff, true, circle.x, circle.y);
            save_best_if_changed(best, saved_best);
        }

        if (kDown & KEY_START) {
            paused = !paused;
            sfx_play(SFX_UI);
            if (paused) save_best_if_changed(best, saved_best);
        }
        if (kDown & KEY_X) {
            sfx_toggle();
            sfx_play(SFX_UI);
        }

        if (!paused) {
            if (miss_flash_ms > 0.0f) miss_flash_ms -= dt_ms;

            if (post_hit_delay_ms > 0.0f) {
                post_hit_delay_ms -= dt_ms;
                if (post_hit_delay_ms <= 0.0f)
                    spawn_circle(&circle, diff, true, circle.x, circle.y);
            } else {
                bool missed = false;

                /* Judge tap before expiry in the same frame */
                if (kDown & KEY_TOUCH) {
                    touchPosition touch;
                    hidTouchRead(&touch);
                    float dx = (float)touch.px - circle.x;
                    float dy = (float)touch.py - circle.y;
                    float hit_r = DIFF_SPECS[diff].radius + HIT_PADDING_PX;

                    if (dx * dx + dy * dy <= hit_r * hit_r) {
                        streak++;
                        sfx_play(SFX_HIT);
                        if (streak == 5 || streak == 10 || streak == 25)
                            sfx_play(SFX_MILESTONE);
                        sad = false;
                        if (streak > best[diff]) best[diff] = streak;
                        circle.active = false;
                        post_hit_delay_ms = DIFF_SPECS[diff].post_hit_delay_ms;
                    } else {
                        missed = true;
                    }
                } else if (streak > 0) {
                    circle.age_ms += dt_ms;
                    missed = circle.age_ms >= DIFF_SPECS[diff].lifetime_ms;
                }

                if (missed) {
                    sfx_play(SFX_MISS);
                    save_best_if_changed(best, saved_best);
                    streak = 0;
                    sad = true;
                    miss_flash_ms = MISS_FLASH_MS;
                    spawn_circle(&circle, diff, true, circle.x, circle.y);
                }
            }

            dancers_update(dt_ms, streak, sad);
        }

        C2D_TextBufClear(text_buf);
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);

        C2D_TargetClear(top, clr_bg_top);
        C2D_SceneBegin(top);
        for (int i = 0; i < 12; i++)
            C2D_DrawRectSolid(0, i * 20.0f, 0.05f, 400, 20,
                              C2D_Color32(8 + i, 27 + i * 2, 45 + i * 2, 255));

        if (vertical) { /* hold like a book, touch screen on the right */
            C2D_ViewTranslate(400.0f, 0.0f);
            C2D_ViewRotate((float)M_PI / 2.0f);
        }

        char line[64];
        rounded_panel(12, 18, 190, 205, 13.0f, C2D_Color32(44, 177, 205, 225));
        rounded_panel(14, 20, 186, 201, 12.0f, C2D_Color32(4, 37, 57, 238));
        rounded_panel(17, 23, 180, 5, 2.5f, C2D_Color32(171, 250, 255, 115));
        snprintf(line, sizeof(line), "STREAK: %" PRIu32, streak);
        draw_text(text_buf, line, 24.0f, 36.0f, 1.8f, clr_accent);
        snprintf(line, sizeof(line), "BEST (%s): %" PRIu32, DIFF_SPECS[diff].name, best[diff]);
        draw_text(text_buf, line, 24.0f, 118.0f, 0.9f, clr_white);
        snprintf(line, sizeof(line), "DIFF: %s  (L/R)", DIFF_SPECS[diff].name);
        draw_text(text_buf, line, 24.0f, 152.0f, 0.8f, clr_white);

        if (paused) draw_text(text_buf, "PAUSED", 24.0f, 181.0f, 1.0f, clr_pause);
        else if (miss_flash_ms > 0.0f) draw_text(text_buf, "MISS!", 24.0f, 181.0f, 1.0f, clr_miss);
        draw_text(text_buf, sfx_enabled() ? "X: SFX ON" : "X: SFX OFF",
                  24.0f, 208.0f, 0.55f, clr_accent);

        if (vertical) C2D_ViewTranslate(-180.0f, 170.0f);
        dancers_draw(streak, sad);
        C2D_ViewReset();

        C2D_TargetClear(bot, clr_bg_bot);
        C2D_SceneBegin(bot);
        for (int i = 0; i < 12; i++)
            C2D_DrawRectSolid(0, i * 20.0f, 0.05f, 320, 20,
                              C2D_Color32(8 + i, 33 + i * 2, 52 + i * 2, 255));

        if (circle.active) {
            float r = DIFF_SPECS[diff].radius;
            float frac = 1.0f - circle.age_ms / DIFF_SPECS[diff].lifetime_ms;
            if (frac < 0.0f) frac = 0.0f;
            C2D_DrawCircleSolid(circle.x, circle.y + 2.0f, 0.5f, r + 10.0f,
                                C2D_Color32(0, 7, 18, 100));
            draw_ring_outline(circle.x, circle.y, r + frac * 8.0f, 3.0f, clr_ring);
            C2D_DrawCircleSolid(circle.x, circle.y, 0.5f, r + 1.0f,
                                C2D_Color32(13, 118, 120, 255));
            C2D_DrawCircleSolid(circle.x, circle.y, 0.5f, r - 1.0f,
                                C2D_Color32(50, 233, 190, 255));
            C2D_DrawCircleSolid(circle.x - r * 0.28f, circle.y - r * 0.34f, 0.5f,
                                r * 0.24f, C2D_Color32(222, 255, 241, 150));
        }

        C3D_FrameEnd(0);
    }

    /* Covers SELECT and closing from the HOME Menu */
    save_best_if_changed(best, saved_best);

    C2D_TextBufDelete(text_buf);
    sfx_shutdown();
    C2D_Fini();
    C3D_Fini();
    romfsExit();
    gfxExit();
    return 0;
}
