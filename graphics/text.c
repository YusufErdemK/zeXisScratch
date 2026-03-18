#include "graphics/include/text.h"
#include "graphics/include/font8x8.h"
#include "graphics/include/primitives.h"

/* Draw single character - support both 8x8 and scaled 16x16 */
void text_draw_char(const fb_t* fb, uint32_t x, uint32_t y, char c, uint32_t fg, uint32_t bg) {
  uint8_t uc = (uint8_t)c;
  if (uc < 32 || uc > 127) uc = (uint8_t)'?';
  const uint8_t* g = font8x8_basic[uc - 32];
  
  for (uint32_t yy = 0; yy < 8; yy++) {
    uint8_t row = g[yy];
    for (uint32_t xx = 0; xx < 8; xx++) {
      uint32_t col = (row & (1u << xx)) ? fg : bg;
      fb_put_px(fb, x + xx, y + yy, col);
    }
  }
}

/* Draw character scaled 2x (16x16) */
void text_draw_char_large(const fb_t* fb, uint32_t x, uint32_t y, char c, uint32_t fg, uint32_t bg) {
  uint8_t uc = (uint8_t)c;
  if (uc < 32 || uc > 127) uc = (uint8_t)'?';
  const uint8_t* g = font8x8_basic[uc - 32];
  
  for (uint32_t yy = 0; yy < 8; yy++) {
    uint8_t row = g[yy];
    for (uint32_t xx = 0; xx < 8; xx++) {
      uint32_t col = (row & (1u << xx)) ? fg : bg;
      /* 2x scaling */
      fb_put_px(fb, x + xx*2, y + yy*2, col);
      fb_put_px(fb, x + xx*2+1, y + yy*2, col);
      fb_put_px(fb, x + xx*2, y + yy*2+1, col);
      fb_put_px(fb, x + xx*2+1, y + yy*2+1, col);
    }
  }
}

/* Draw string normal size */
void text_draw(const fb_t* fb, uint32_t x, uint32_t y, const char* s, uint32_t fg, uint32_t bg) {
  uint32_t cx = x;
  for (; *s; s++) {
    if (*s == '\n') {
      cx = x;
      y += 10;
      continue;
    }
    text_draw_char(fb, cx, y, *s, fg, bg);
    cx += 8;
  }
}

/* Draw string large (2x scaled) */
void text_draw_large(const fb_t* fb, uint32_t x, uint32_t y, const char* s, uint32_t fg, uint32_t bg) {
  uint32_t cx = x;
  for (; *s; s++) {
    if (*s == '\n') {
      cx = x;
      y += 20;
      continue;
    }
    text_draw_char_large(fb, cx, y, *s, fg, bg);
    cx += 16;
  }
}

/* Get string width in pixels (normal) */
int text_width(const char* s) {
  int w = 0;
  for (; *s; s++) {
    if (*s == '\n') break;
    w += 8;
  }
  return w;
}

/* Get string width in pixels (large) */
int text_width_large(const char* s) {
  int w = 0;
  for (; *s; s++) {
    if (*s == '\n') break;
    w += 16;
  }
  return w;
}
