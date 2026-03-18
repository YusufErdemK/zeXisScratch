#pragma once

#include <stdint.h>
#include "graphics/include/fb.h"

void prim_fill_circle(const fb_t* fb, int cx, int cy, int r, uint32_t color);
void prim_rounded_rect(const fb_t* fb, int x, int y, int w, int h, int radius, uint32_t color);
void prim_rect_shadow(const fb_t* fb, int x, int y, int w, int h, int radius, int shadow_size);
void prim_hline(const fb_t* fb, int x, int y, int len, uint32_t color);
void prim_vline(const fb_t* fb, int x, int y, int len, uint32_t color);
uint32_t prim_blend(uint32_t fg, uint32_t bg, uint8_t alpha);
