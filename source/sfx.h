#pragma once

#include <stdbool.h>

typedef enum {
    SFX_HIT,
    SFX_MILESTONE,
    SFX_UI,
    SFX_MENU_OPEN,
    SFX_MENU_CLOSE,
    SFX_MISS,
    SFX_COUNT
} SfxCue;

void sfx_init(void);
void sfx_shutdown(void);
void sfx_play(SfxCue cue);
void sfx_music(bool play);
void sfx_toggle(void);
bool sfx_enabled(void);
