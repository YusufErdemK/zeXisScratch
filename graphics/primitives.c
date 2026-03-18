#include "graphics/include/primitives.h"

static inline int abs_i(int x) { return x < 0 ? -x : x; }

uint32_t prim_blend(uint32_t fg, uint32_t bg, uint8_t alpha) {
  uint32_t fa = (fg >> 24) & 0xFF;
  uint32_t fr = (fg >> 16) & 0xFF;
  uint32_t fg_ = (fg >> 8) & 0xFF;
  uint32_t fb_ = fg & 0xFF;
  uint32_t br = (bg >> 16) & 0xFF;
  uint32_t bg_ = (bg >> 8) & 0xFF;
  uint32_t bb_ = bg & 0xFF;
  uint32_t a = (alpha * fa) / 255;
  uint32_t ia = 255 - a;
  uint32_t r = (fr * a + br * ia) / 255;
  uint32_t g = (fg_ * a + bg_ * ia) / 255;
  uint32_t b = (fb_ * a + bb_ * ia) / 255;
  return 0xFF000000u | (r << 16) | (g << 8) | b;
}

void prim_fill_circle(const fb_t* fb, int cx, int cy, int r, uint32_t color) {
  int r2 = r * r;
  for (int dy = -r; dy <= r; dy++) {
    for (int dx = -r; dx <= r; dx++) {
      if (dx * dx + dy * dy <= r2) {
        int x = cx + dx;
        int y = cy + dy;
        if (x >= 0 && x < (int)fb->width && y >= 0 && y < (int)fb->height)
          fb_put_px(fb, (uint32_t)x, (uint32_t)y, color);
      }
    }
  }
}

void prim_rounded_rect(const fb_t* fb, int x, int y, int w, int h, int radius, uint32_t color) {
  if (radius <= 0) {
    fb_fill_rect(fb, (uint32_t)x, (uint32_t)y, (uint32_t)w, (uint32_t)h, color);
    return;
  }
  if (radius > w / 2) radius = w / 2;
  if (radius > h / 2) radius = h / 2;

  int cx1 = x + radius, cx2 = x + w - radius - 1;
  int cy1 = y + radius, cy2 = y + h - radius - 1;

  fb_fill_rect(fb, (uint32_t)(x + radius), (uint32_t)y, (uint32_t)(w - 2 * radius), (uint32_t)h, color);
  fb_fill_rect(fb, (uint32_t)x, (uint32_t)(y + radius), (uint32_t)radius, (uint32_t)(h - 2 * radius), color);
  fb_fill_rect(fb, (uint32_t)(x + w - radius), (uint32_t)(y + radius), (uint32_t)radius, (uint32_t)(h - 2 * radius), color);

  prim_fill_circle(fb, cx1, cy1, radius, color);
  prim_fill_circle(fb, cx2, cy1, radius, color);
  prim_fill_circle(fb, cx1, cy2, radius, color);
  prim_fill_circle(fb, cx2, cy2, radius, color);
}

void prim_rect_shadow(const fb_t* fb, int x, int y, int w, int h, int radius, int shadow_size) {
  for (int s = shadow_size; s >= 1; s--) {
    uint8_t a = 40 - (s * 35 / shadow_size);
    if (a < 8) a = 8;
    uint32_t c = 0xFF000000u | ((a / 2) << 16) | ((a / 2) << 8) | (a / 2);
    prim_rounded_rect(fb, x + s, y + s, w + 2, h + 2, radius + s, c);
  }
}

void prim_hline(const fb_t* fb, int x, int y, int len, uint32_t color) {
  if (len <= 0) return;
  fb_fill_rect(fb, (uint32_t)x, (uint32_t)y, (uint32_t)len, 1, color);
}

void prim_vline(const fb_t* fb, int x, int y, int len, uint32_t color) {
  if (len <= 0) return;
  fb_fill_rect(fb, (uint32_t)x, (uint32_t)y, 1, (uint32_t)len, color);
}
