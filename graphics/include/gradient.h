#pragma once

#include <stdint.h>
#include "graphics/include/fb.h"

void gradient_vertical(const fb_t* fb, int x, int y, int w, int h, uint32_t top, uint32_t bottom);
