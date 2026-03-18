#pragma once

#include <stdint.h>
#include <stddef.h>

typedef struct {
  uint32_t* addr;
  uint32_t width;
  uint32_t height;
  uint32_t pitch_bytes;
  uint8_t bpp;
} fb_t;

void fb_init(fb_t* fb, uint32_t addr, uint32_t width, uint32_t height, uint32_t pitch_bytes, uint8_t bpp);
void fb_put_px(const fb_t* fb, uint32_t x, uint32_t y, uint32_t rgba);
void fb_fill_rect(const fb_t* fb, uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t rgba);

