#include "graphics/include/fb.h"

void fb_init(fb_t* fb, uint32_t addr, uint32_t width, uint32_t height, uint32_t pitch_bytes, uint8_t bpp) {
  fb->addr = (uint32_t*)(uintptr_t)addr;
  fb->width = width;
  fb->height = height;
  fb->pitch_bytes = pitch_bytes;
  fb->bpp = bpp;
}

void fb_put_px(const fb_t* fb, uint32_t x, uint32_t y, uint32_t rgba) {
  if (!fb || !fb->addr) return;
  if (x >= fb->width || y >= fb->height) return;
  uint8_t* row = (uint8_t*)fb->addr + (y * fb->pitch_bytes);
  ((uint32_t*)row)[x] = rgba;
}

void fb_fill_rect(const fb_t* fb, uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t rgba) {
  if (!fb || !fb->addr) return;
  if (x >= fb->width || y >= fb->height) return;
  if (x + w > fb->width) w = fb->width - x;
  if (y + h > fb->height) h = fb->height - y;
  for (uint32_t yy = 0; yy < h; yy++) {
    uint8_t* row = (uint8_t*)fb->addr + ((y + yy) * fb->pitch_bytes);
    uint32_t* p = (uint32_t*)row + x;
    for (uint32_t xx = 0; xx < w; xx++) p[xx] = rgba;
  }
}

