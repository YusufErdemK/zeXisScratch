#pragma once

#include <stdint.h>
#include "graphics/include/fb.h"

void text_draw_char(const fb_t* fb, uint32_t x, uint32_t y, char c, uint32_t fg, uint32_t bg);
void text_draw_char_large(const fb_t* fb, uint32_t x, uint32_t y, char c, uint32_t fg, uint32_t bg);
void text_draw(const fb_t* fb, uint32_t x, uint32_t y, const char* s, uint32_t fg, uint32_t bg);
void text_draw_large(const fb_t* fb, uint32_t x, uint32_t y, const char* s, uint32_t fg, uint32_t bg);
int text_width(const char* s);
int text_width_large(const char* s);
