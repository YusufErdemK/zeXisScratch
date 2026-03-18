#include "graphics/include/fb.h"
#include "graphics/include/text.h"
#include "graphics/include/theme.h"
#include "graphics/include/primitives.h"

#define TITLE_H 28
#define TRAFFIC_X 12
#define TRAFFIC_Y 8
#define TRAFFIC_R 6
#define WIN_RADIUS 10
#define WIN_SHADOW 8

void window_draw(const fb_t* fb, int x, int y, int w, int h, const char* title) {
  prim_rect_shadow(fb, x + 4, y + 4, w, h, WIN_RADIUS, WIN_SHADOW);
  prim_rounded_rect(fb, x, y, w, h, WIN_RADIUS, THEME_WINDOW_BG);
  fb_fill_rect(fb, (uint32_t)(x + WIN_RADIUS), (uint32_t)y, (uint32_t)(w - 2*WIN_RADIUS), (uint32_t)TITLE_H, THEME_WINDOW_TITLE);
  prim_rounded_rect(fb, x, y, w, TITLE_H + WIN_RADIUS, WIN_RADIUS, THEME_WINDOW_TITLE);
  prim_hline(fb, x, y + TITLE_H, w, THEME_WINDOW_BORDER);

  int cx = x + TRAFFIC_X;
  int cy = y + TRAFFIC_Y;
  prim_fill_circle(fb, cx, cy, TRAFFIC_R, THEME_BTN_CLOSE);
  prim_fill_circle(fb, cx + 20, cy, TRAFFIC_R, THEME_BTN_MIN);
  prim_fill_circle(fb, cx + 40, cy, TRAFFIC_R, THEME_BTN_MAX);

  text_draw(fb, (uint32_t)(x + 72), (uint32_t)(y + 8), title, THEME_WINDOW_TITLE_TEXT, THEME_WINDOW_TITLE);
}
