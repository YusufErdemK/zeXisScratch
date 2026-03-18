#include "graphics/include/fb.h"
#include "graphics/include/text.h"
#include "graphics/include/theme.h"
#include "graphics/include/primitives.h"

#define DOCK_H 72
#define DOCK_PAD 16
#define ICON_SZ 48
#define ICON_BOUNCE 8

typedef struct {
  int x, y, w, h;
  const char* label;
  void (*draw_icon)(const fb_t*, int, int, int, int);
} dock_icon_t;

static void draw_finder_icon(const fb_t* fb, int x, int y, int sz, int hover) {
  uint32_t bg = hover ? 0xFFB8D4E8u : 0xFFD0E4F8u;
  uint32_t face = 0xFFFFFFFFu;
  int c = sz / 2;
  prim_rounded_rect(fb, x, y, sz, sz, sz/6, bg);
  prim_fill_circle(fb, x + c, y + c, sz/4, face);
  prim_fill_circle(fb, x + c - sz/6, y + c - sz/6, sz/12, 0xFF6090D0u);
  prim_fill_circle(fb, x + c + sz/6, y + c + sz/6, sz/12, 0xFF6090D0u);
}

static void draw_folder_icon(const fb_t* fb, int x, int y, int sz, int hover) {
  uint32_t body = hover ? 0xFFE8B84Au : 0xFFF5C842u;
  uint32_t tab = hover ? 0xFFD4A337u : 0xFFE8B84Au;
  int r = sz / 8;
  int tab_w = sz * 5 / 12;
  int tab_h = sz / 6;
  prim_rounded_rect(fb, x + 2, y + tab_h, sz - 4, sz - tab_h - 2, r, body);
  prim_rounded_rect(fb, x + 4, y, tab_w, tab_h + 2, r/2, tab);
}

static void draw_notepad_icon(const fb_t* fb, int x, int y, int sz, int hover) {
  uint32_t bg = hover ? 0xFFE8F4FFu : 0xFFF5FAFFu;
  uint32_t bar = THEME_ACCENT;
  prim_rounded_rect(fb, x, y, sz, sz, sz/8, bg);
  fb_fill_rect(fb, (uint32_t)(x+4), (uint32_t)(y+8), (uint32_t)(sz-8), 6, bar);
  for (int i = 0; i < 4; i++)
    fb_fill_rect(fb, (uint32_t)(x+8), (uint32_t)(y+22+i*8), (uint32_t)(sz-16), 2, 0xFFB0B8C0u);
}

static void draw_terminal_icon(const fb_t* fb, int x, int y, int sz, int hover) {
  uint32_t bg = hover ? 0xFF2A2A2Eu : 0xFF1E1E1Eu;
  uint32_t text = 0xFFEBEBEBu;
  prim_rounded_rect(fb, x, y, sz, sz, sz/8, bg);
  fb_fill_rect(fb, (uint32_t)(x+6), (uint32_t)(y+8), (uint32_t)(sz-12), 2, text);
  fb_fill_rect(fb, (uint32_t)(x+6), (uint32_t)(y+14), (uint32_t)(sz-12), 2, text);
  fb_fill_rect(fb, (uint32_t)(x+6), (uint32_t)(y+20), (uint32_t)(sz/2), 2, text);
  fb_fill_rect(fb, (uint32_t)(x+6), (uint32_t)(y+26), (uint32_t)(sz-12), 2, text);
  prim_fill_circle(fb, x + sz - 10, y + sz - 10, 3, 0xFF28CA42u);
}

void dock_draw(const fb_t* fb, int hover_idx) {
  int dock_w = 4 * (ICON_SZ + DOCK_PAD) + 2 * DOCK_PAD;
  int dock_x = ((int)fb->width - dock_w) / 2;
  int dock_y = (int)fb->height - DOCK_H - DOCK_PAD;
  int r = 16;

  prim_rounded_rect(fb, dock_x - 2, dock_y - 2, dock_w + 4, DOCK_H + 4, r + 2, THEME_DOCK_BORDER);
  prim_rounded_rect(fb, dock_x, dock_y, dock_w, DOCK_H, r, THEME_DOCK_BG);

  int icons[] = {1, 2, 3, 4};
  const char* labels[] = {"Finder", "TextEdit", "Terminal", "Bilgisayar"};
  
  int base_x = dock_x + DOCK_PAD;
  int base_y = dock_y + (DOCK_H - ICON_SZ) / 2;

  for (int i = 0; i < 4; i++) {
    int ix = base_x + i * (ICON_SZ + DOCK_PAD);
    int iy = base_y + (hover_idx == i ? -ICON_BOUNCE : 0);
    int id = icons[i];
    
    if (id == 1) draw_finder_icon(fb, ix, iy, ICON_SZ, hover_idx == i);
    else if (id == 2) draw_notepad_icon(fb, ix, iy, ICON_SZ, hover_idx == i);
    else if (id == 3) draw_terminal_icon(fb, ix, iy, ICON_SZ, hover_idx == i);
    else draw_folder_icon(fb, ix, iy, ICON_SZ, hover_idx == i);
    
    text_draw(fb, (uint32_t)(ix - 4), (uint32_t)(dock_y + DOCK_H - 2), labels[i], THEME_TEXT_SECONDARY, THEME_DOCK_BG);
  }
}

int dock_hit_test(const fb_t* fb, int mx, int my) {
  int dock_w = 4 * (ICON_SZ + DOCK_PAD) + 2 * DOCK_PAD;
  int dock_x = ((int)fb->width - dock_w) / 2;
  int dock_y = (int)fb->height - DOCK_H - DOCK_PAD;
  int base_x = dock_x + DOCK_PAD;
  int base_y = dock_y + (DOCK_H - ICON_SZ) / 2;
  
  for (int i = 0; i < 4; i++) {
    int ix = base_x + i * (ICON_SZ + DOCK_PAD);
    if (mx >= ix && mx < ix + ICON_SZ && my >= base_y - ICON_BOUNCE && my < base_y + ICON_SZ)
      return i;
  }
  return -1;
}