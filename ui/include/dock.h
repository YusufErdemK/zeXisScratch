#pragma once

#include "graphics/include/fb.h"

void dock_draw(const fb_t* fb, int hover_idx);
int dock_hit_test(const fb_t* fb, int mx, int my);
