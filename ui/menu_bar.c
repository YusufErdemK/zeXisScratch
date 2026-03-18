#include "graphics/include/fb.h"
#include "graphics/include/text.h"
#include "graphics/include/theme.h"
#include "graphics/include/primitives.h"
#include "kernel/include/serial.h"

#define MENU_BAR_H 24

extern uint32_t uptime_seconds;

void menu_bar_draw(const fb_t* fb) {
  fb_fill_rect(fb, 0, 0, fb->width, MENU_BAR_H, THEME_MENU_BAR);
  prim_hline(fb, 0, MENU_BAR_H - 1, (int)fb->width, THEME_MENU_BAR_BORDER);

  text_draw(fb, 12, 6, "  ZeXis", THEME_MENU_TEXT, THEME_MENU_BAR);
  text_draw(fb, 100, 6, "File", THEME_MENU_TEXT, THEME_MENU_BAR);
  text_draw(fb, 140, 6, "Edit", THEME_MENU_TEXT, THEME_MENU_BAR);
  text_draw(fb, 180, 6, "View", THEME_MENU_TEXT, THEME_MENU_BAR);
  text_draw(fb, 220, 6, "Window", THEME_MENU_TEXT, THEME_MENU_BAR);
  text_draw(fb, 280, 6, "Help", THEME_MENU_TEXT, THEME_MENU_BAR);

  /* Saat - işlevli */
  char time_str[16];
  uint32_t hours = (uptime_seconds / 3600) % 24;
  uint32_t mins = (uptime_seconds / 60) % 60;
  
  time_str[0] = '0' + (hours / 10);
  time_str[1] = '0' + (hours % 10);
  time_str[2] = ':';
  time_str[3] = '0' + (mins / 10);
  time_str[4] = '0' + (mins % 10);
  time_str[5] = '\0';

  int clock_x = (int)fb->width - 70;
  text_draw(fb, (uint32_t)clock_x, 6, time_str, THEME_MENU_TEXT_DIM, THEME_MENU_BAR);
}
