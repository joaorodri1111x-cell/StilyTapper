#include <3ds.h>
#include <stdio.h>
#include "menu.h"
#include "updater.h"

enum { M_MAIN, M_OLD, M_STYLE, M_DIFF };

static void text(C2D_TextBuf buf, const char *s, float cx, float y, float sc, u32 col) {
    C2D_Text t;
    C2D_TextParse(&t, buf, s);
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_WithColor | C2D_AlignCenter, cx, y, 0.6f, sc, sc, col);
}
static void button(C2D_TextBuf buf, int i, const char *s) {
    float y = 45.0f + i * 62.0f;
    C2D_DrawRectSolid(50, y, 0.5f, 220, 48, C2D_Color32(0x2A, 0x6F, 0xDB, 0xFF));
    text(buf, s, 160, y + 11, 0.85f, C2D_Color32(255, 255, 255, 255));
}
static void draw(C3D_RenderTarget *top, C3D_RenderTarget *bot, C2D_TextBuf buf, int screen, const char *note) {
    u32 bg = C2D_Color32(0x10, 0x18, 0x28, 0xFF), white = C2D_Color32(0xF4, 0xF8, 0xFF, 0xFF);
    u32 body = C2D_Color32(0xC9, 0xD1, 0xDC, 0xFF), ink = C2D_Color32(0x3A, 0x46, 0x58, 0xFF);
    C2D_TextBufClear(buf);
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    C2D_TargetClear(top, bg);
    C2D_SceneBegin(top);
    text(buf, "StilyTapper", 200, 30, 1.6f, C2D_Color32(0x4C, 0xD4, 0xFF, 0xFF));
    /* stylus with engraved name */
    C2D_DrawRectSolid(60, 112, 0.5f, 250, 30, body);
    C2D_DrawRectSolid(46, 112, 0.5f, 14, 30, ink);
    C2D_DrawTriangle(310, 112, body, 310, 142, body, 352, 127, body, 0.5f);
    text(buf, "StilyTapper", 185, 117, 0.7f, ink);
    text(buf, "Played better with a stylus", 200, 165, 0.55f, white);
    text(buf, "v" APP_VERSION "   START: quit", 200, 215, 0.45f, white);
    C2D_TargetClear(bot, bg);
    C2D_SceneBegin(bot);
    text(buf, note, 160, 12, 0.6f, white);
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
    if (!checked) {
        char latest[24];
        checked = true;
        draw(top, bot, buf, -1, "Checking version...");
        if (update_check(latest, sizeof latest)) {
            snprintf(note, sizeof note, "Your version is obsolete (new: %s)", latest);
            screen = M_OLD;
        }
    }
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        if (down & KEY_START) return false;
        if (down & KEY_B) screen = M_MAIN;
        int hit = -1;
        if (down & KEY_TOUCH) {
            touchPosition p;
            hidTouchRead(&p);
            for (int i = 0; i < 3; i++)
                if (p.px >= 50 && p.px < 270 && p.py >= 45 + i * 62 && p.py < 93 + i * 62) hit = i;
        }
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
            return true;
        }
        draw(top, bot, buf, screen, screen == M_MAIN || screen == M_OLD ? note : "B: back");
    }
    return false;
}
