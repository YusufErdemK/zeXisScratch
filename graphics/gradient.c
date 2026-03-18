#include "graphics/include/gradient.h"

static uint32_t lerp_color(uint32_t a, uint32_t b, uint32_t t, uint32_t div) {
  uint32_t ar = (a >> 16) & 0xFF, ag = (a >> 8) & 0xFF, ab = a & 0xFF;
  uint32_t br = (b >> 16) & 0xFF, bg = (b >> 8) & 0xFF, bb = b & 0xFF;
  uint32_t r = ar + (int)(br - ar) * t / div;
  uint32_t g = ag + (int)(bg - ag) * t / div;
  uint32_t b_ = ab + (int)(bb - ab) * t / div;
  return 0xFF000000u | (r << 16) | (g << 8) | b_;
}

void gradient_vertical(const fb_t* fb, int x, int y, int w, int h, uint32_t top, uint32_t bottom) {
  if (h <= 0 || w <= 0) return;
  uint32_t div = (uint32_t)(h - 1);
  for (int row = 0; row < h; row++) {
    uint32_t c = div ? lerp_color(top, bottom, (uint32_t)row, div) : top;
    fb_fill_rect(fb, (uint32_t)x, (uint32_t)(y + row), (uint32_t)w, 1, c);
  }
}
