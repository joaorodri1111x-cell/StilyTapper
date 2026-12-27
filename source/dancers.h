#pragma once

#include <stdbool.h>
#include <stdint.h>

void dancers_update(float dt_ms, uint32_t streak, bool sad);
void dancers_draw(uint32_t streak, bool sad);
