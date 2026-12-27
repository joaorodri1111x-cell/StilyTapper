#pragma once
#include <citro2d.h>
#include <stdbool.h>
/* Runs the menus. Returns false to quit. */
bool menu_run(C3D_RenderTarget *top, C3D_RenderTarget *bot, C2D_TextBuf buf, int *diff, bool *vertical);
