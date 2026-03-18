#pragma once

#include "graphics/include/fb.h"

#define WINDOW_TITLE_HEIGHT 28

void window_draw(const fb_t* fb, int x, int y, int w, int h, const char* title);
