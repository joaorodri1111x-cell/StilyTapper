#include <3ds.h>
#include <stdio.h>
#include "menu.h"
#include "sfx.h"
#include "updater.h"

enum { M_MAIN, M_OLD, M_STYLE, M_DIFF };

static u32 color(u8 r, u8 g, u8 b, u8 a) {
    return C2D_Color32(r, g, b, a);
}

static void rounded_rect(float x, float y, float w, float h, float radius, u32 col) {
    C2D_DrawRectSolid(x + radius, y, 0.45f, w - radius * 2.0f, h, col);
    C2D_DrawRectSolid(x, y + radius, 0.45f, w, h - radius * 2.0f, col);
    C2D_DrawCircleSolid(x + radius, y + radius, 0.45f, radius, col);
    C2D_DrawCircleSolid(x + w - radius, y + radius, 0.45f, radius, col);
    C2D_DrawCircleSolid(x + radius, y + h - radius, 0.45f, radius, col);
    C2D_DrawCircleSolid(x + w - radius, y + h - radius, 0.45f, radius, col);
}

static void glass_panel(float x, float y, float w, float h) {
    rounded_rect(x, y, w, h, 14.0f, color(5, 35, 57, 245));
    rounded_rect(x + 2, y + 2, w - 4, h - 4, 12.0f, color(11, 57, 81, 235));
    rounded_rect(x + 8, y + 5, w - 16, 5, 2.5f, color(160, 247, 255, 95));
    rounded_rect(x + 8, y + h - 9, w - 16, 2, 1.0f, color(85, 242, 217, 115));
}

static void text(C2D_TextBuf buf, const char *s, float cx, float y, float sc, u32 col) {
    C2D_Text t;
    C2D_TextParse(&t, buf, s);
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_WithColor | C2D_AlignCenter, cx, y, 0.6f, sc, sc, col);
}
static void button(C2D_TextBuf buf, int i, const char *s) {
    float y = 45.0f + i * 62.0f;
    rounded_rect(49, y + 4, 222, 48, 14, color(2, 27, 46, 255));
    rounded_rect(50, y, 220, 48, 13, color(29, 150, 203, 255));
    rounded_rect(53, y + 2, 214, 42, 11, color(34, 108, 157, 255));
    rounded_rect(58, y + 4, 204, 10, 5, color(183, 250, 255, 105));
    rounded_rect(60, y + 43, 200, 2, 1, color(180, 255, 232, 175));
    text(buf, s, 160, y + 11, 0.85f, color(255, 255, 255, 255));
}

static void draw(C3D_RenderTarget *top, C3D_RenderTarget *bot, C2D_TextBuf buf, int screen, const char *note) {
    u32 bg = color(7, 25, 43, 255), white = color(246, 254, 255, 255);
    C2D_TextBufClear(buf);
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    C2D_TargetClear(top, bg);
    C2D_SceneBegin(top);
    for (int i = 0; i < 12; i++)
        C2D_DrawRectSolid(0, i * 20.0f, 0.05f, 400, 20, color(7 + i, 25 + i * 2, 43 + i * 2, 255));
    C2D_DrawCircleSolid(318, 83, 0.2f, 70, color(39, 195, 207, 32));
    glass_panel(18, 22, 364, 196);
    text(buf, "StilyTapper", 200, 48, 1.7f, color(103, 232, 255, 255));
    text(buf, "A little burst of aqua arcade fun", 200, 93, 0.65f, white);
    rounded_rect(68, 128, 264, 3, 1.5f, color(124, 255, 222, 170));
    text(buf, "Played better with a stylus", 200, 151, 0.65f, white);
    char sound_line[32];
    snprintf(sound_line, sizeof sound_line, "X: AUDIO %s", sfx_enabled() ? "ON" : "OFF");
    text(buf, sound_line, 200, 177, 0.5f, color(183, 246, 255, 255));
    text(buf, "v" APP_VERSION "   START: quit", 200, 200, 0.5f, color(181, 232, 245, 255));
    C2D_TargetClear(bot, bg);
    C2D_SceneBegin(bot);
    for (int i = 0; i < 12; i++)
        C2D_DrawRectSolid(0, i * 20.0f, 0.05f, 320, 20, color(7 + i, 25 + i * 2, 43 + i * 2, 255));
    glass_panel(12, 31, 296, 196);
    text(buf, note, 160, 11, 0.6f, white);
    if (screen == M_MAIN) button(buf, 1, "PLAY");
    if (screen == M_OLD) { button(buf, 0, "Update"); button(buf, 1, "Keep playing"); }
    if (screen == M_STYLE) { button(buf, 0, "Play vertical"); button(buf, 1, "Play horizontal"); }
    if (screen == M_DIFF) { button(buf, 0, "Easy"); button(buf, 1, "Normal"); button(buf, 2, "Hard"); }
    C3D_FrameEnd(0);
}
bool menu_run(C3D_RenderTarget *top, C3D_RenderTarget *bot, C2D_TextBuf buf, int *diff, bool *vertical) {
    static bool checked = false;
    static char note[64] = "";
    int screen = M_MAIN;
    sfx_play(SFX_MENU_OPEN);
    if (!checked) {
        char latest[24];
        checked = true;
        draw(top, bot, buf, -1, "Checking version...");
        UpdateCheckResult result = update_check(latest, sizeof latest);
        if (result == UPDATE_CHECK_AVAILABLE) {
            snprintf(note, sizeof note, "Your version is obsolete (new: %s)", latest);
            screen = M_OLD;
        } else if (result == UPDATE_CHECK_FAILED) {
            snprintf(note, sizeof note, "Update check unavailable.");
        }
    }
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        if (down & KEY_START) {
            sfx_play(SFX_MENU_CLOSE);
            return false;
        }
        if (down & KEY_X) {
            sfx_toggle();
            sfx_play(SFX_UI);
        }
        if (down & KEY_B) {
            screen = M_MAIN;
            sfx_play(SFX_UI);
        }
        int hit = -1;
        if (down & KEY_TOUCH) {
            touchPosition p;
            hidTouchRead(&p);
            for (int i = 0; i < 3; i++)
                if (p.px >= 50 && p.px < 270 && p.py >= 45 + i * 62 && p.py < 93 + i * 62) hit = i;
        }
        if (hit >= 0) sfx_play(SFX_UI);
        if (screen == M_MAIN && hit == 1) screen = M_STYLE;
        else if (screen == M_OLD && hit == 1) screen = M_MAIN;
        else if (screen == M_OLD && hit == 0) {
            draw(top, bot, buf, -1, "Updating, don't turn off...");
            bool ok = update_install();
            snprintf(note, sizeof note, ok ? "Updated! Close and reopen." : "Update failed.");
            screen = M_MAIN;
        } else if (screen == M_STYLE && (hit == 0 || hit == 1)) {
            *vertical = hit == 0;
            screen = M_DIFF;
        } else if (screen == M_DIFF && hit >= 0) {
            *diff = hit;
            sfx_play(SFX_MENU_CLOSE);
            return true;
        }
        draw(top, bot, buf, screen, screen == M_MAIN || screen == M_OLD ? note : "B: back");
    }
    return false;
}
