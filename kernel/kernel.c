#include <stdint.h>
#include <string.h>
#include "kernel/include/kernel.h"
#include "kernel/include/vga.h"
#include "kernel/include/io.h"
#include "kernel/include/idt.h"
#include "graphics/include/fb.h"
#include "graphics/include/text.h"
#include "graphics/include/theme.h"
#include "graphics/include/primitives.h"
#include "graphics/include/gradient.h"
#include "ui/include/menu_bar.h"
#include "ui/include/dock.h"
#include "ui/include/window.h"
#include "ui/include/terminal.h"
#include "drivers/include/mouse.h"
#include "drivers/include/keyboard.h"
#include "kernel/include/mb2.h"
#include "kernel/include/serial.h"

/* ============================================================================
   GLOBAL STATE
   ============================================================================ */

#define MAX_FB_W 1920
#define MAX_FB_H 1080

static uint32_t backbuffer[MAX_FB_W * MAX_FB_H];
uint32_t uptime_seconds = 0;

typedef struct { int x, y, w, h; } rect_t;
static inline int pt_in(int px, int py, rect_t r) {
  return px >= r.x && py >= r.y && px < r.x + r.w && py < r.y + r.h;
}

typedef struct {
  char cpu_model[64];
  uint32_t cpu_count;
  uint32_t ram_mb;
  char os_version[32];
} system_info_t;

typedef struct {
  char path[256];
  char items[32][64];
  int item_count;
} file_browser_t;

typedef struct {
  char content[4096];
  int content_len;
  char filename[128];
} notepad_t;

typedef struct {
  int x, y, width, height;
  int is_dragging, drag_offset_x, drag_offset_y;
  int is_open;
} window_state_t;

static system_info_t global_sys;
static file_browser_t global_fb;
static notepad_t global_notepad;
static terminal_t global_terminal;
static term_input_t term_input = {0};

static window_state_t win_system = {.width = 480, .height = 320};
static window_state_t win_finder = {.width = 520, .height = 360};
static window_state_t win_notepad = {.width = 540, .height = 400};
static window_state_t win_terminal = {.width = 800, .height = 500};

static volatile int should_exit = 0;

/* ============================================================================
   UTILITIES
   ============================================================================ */

static void itoa(int num, char* buf) {
  if (num == 0) { buf[0] = '0'; buf[1] = '\0'; return; }
  int neg = (num < 0);
  if (neg) num = -num;
  char tmp[32];
  int i = 0;
  while (num > 0) { tmp[i++] = '0' + (num % 10); num /= 10; }
  if (neg) buf[0] = '-', buf++;
  for (int j = i - 1; j >= 0; j--) *buf++ = tmp[j];
  *buf = '\0';
}

static char* strcat_custom(char* dest, const char* src) {
  while (*dest) dest++;
  while (*src) *dest++ = *src++;
  *dest = '\0';
  return dest;
}

/* ============================================================================
   SYSTEM INFO DETECTION
   ============================================================================ */

static void detect_cpu_info(system_info_t* sys) {
  uint32_t eax, ebx, ecx, edx;
  __asm__ volatile("cpuid" : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx) : "a"(0));
  __asm__ volatile("cpuid" : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx) : "a"(1));
  sys->cpu_count = (ebx >> 16) & 0xFF;
  if (sys->cpu_count == 0) sys->cpu_count = 1;
  strcpy(sys->cpu_model, "Intel Compatible");
}

static void detect_ram_info(system_info_t* sys, uint32_t mb2_ptr) {
  uint32_t* mbt = (uint32_t*)mb2_ptr;
  uint32_t size = mbt[0];
  sys->ram_mb = 32;
  for (uint32_t i = 8; i + 8 <= size; ) {
    uint32_t* tag = (uint32_t*)(mb2_ptr + i);
    if (tag[0] == 6) {
      sys->ram_mb = tag[2] / (1024 * 1024);
      if (sys->ram_mb == 0) sys->ram_mb = 32;
      break;
    }
    i += (tag[1] + 7) & ~7u;
  }
}

static void init_system_info(system_info_t* sys, uint32_t mb2_ptr) {
  strcpy(sys->os_version, "1.0");
  sys->cpu_count = 1;
  detect_cpu_info(sys);
  detect_ram_info(sys, mb2_ptr);
}

static void init_file_browser(file_browser_t* fb) {
  strcpy(fb->path, "/");
  strcpy(fb->items[0], "..");
  strcpy(fb->items[1], "bin");
  strcpy(fb->items[2], "dev");
  strcpy(fb->items[3], "home");
  strcpy(fb->items[4], "usr");
  fb->item_count = 5;
}

static void init_notepad(notepad_t* np) {
  strcpy(np->filename, "Untitled");
  np->content[0] = '\0';
  np->content_len = 0;
}

/* ============================================================================
   CURSOR
   ============================================================================ */

static const char cursor_map[] =
  "X           "
  "XX          "
  "X.X         "
  "X..X        "
  "X...X       "
  "X....X      "
  "X.....X     "
  "X......X    "
  "X.......X   "
  "X........X  "
  "X.....XXXX  "
  "X..X..X     "
  "X.X X..X    "
  "XX  X..X    "
  "X    X..X   "
  "     XXXX   ";

static void draw_cursor(const fb_t* fb, int x, int y) {
  for (int r = 0; r < 16; r++) {
    for (int c = 0; c < 12; c++) {
      char p = cursor_map[r * 12 + c];
      if (p == 'X') fb_put_px(fb, (uint32_t)(x + c), (uint32_t)(y + r), 0xFF000000);
      else if (p == '.') fb_put_px(fb, (uint32_t)(x + c), (uint32_t)(y + r), 0xFFFFFFFF);
    }
  }
}

/* ============================================================================
   ICONS
   ============================================================================ */

static void draw_computer_icon(const fb_t* fb, int x, int y, int hover) {
  int sz = 64;
  int bounce = hover ? -4 : 0;
  int iy = y + bounce;
  uint32_t bg = hover ? 0xFFB8D4F0u : 0xFFD0E4F8u;
  prim_rounded_rect(fb, x, iy, sz, sz, 12, bg);
  prim_fill_circle(fb, x + sz/2, iy + sz/2, sz/4, 0xFFFFFFFFu);
  prim_fill_circle(fb, x + sz/3, iy + sz/3, sz/12, THEME_ACCENT);
  prim_fill_circle(fb, x + sz*2/3, iy + sz*2/3, sz/12, THEME_ACCENT);
  text_draw(fb, (uint32_t)(x - 8), (uint32_t)(y + sz + 6), "Bilgisayarim", THEME_TEXT_PRIMARY, THEME_DESKTOP_TOP);
}

/* ============================================================================
   WINDOWS
   ============================================================================ */

static void draw_system_window(const fb_t* fb, window_state_t* win) {
  window_draw(fb, win->x, win->y, win->width, win->height, "Bilgisayar Hakkinda");
  int wx = win->x, wy = win->y;
  int y = wy + 50;
  char buf[128];

  text_draw(fb, (uint32_t)(wx + 24), (uint32_t)y, "ZeXis OS", THEME_ACCENT, THEME_WINDOW_BG);
  y += 28;
  strcpy(buf, "Surum: ");
  strcat_custom(buf, global_sys.os_version);
  text_draw(fb, (uint32_t)(wx + 24), (uint32_t)y, buf, THEME_TEXT_PRIMARY, THEME_WINDOW_BG);
  y += 24;
  text_draw(fb, (uint32_t)(wx + 24), (uint32_t)y, "Kernel: x86-32", THEME_TEXT_SECONDARY, THEME_WINDOW_BG);
  y += 24;
  strcpy(buf, "CPU: ");
  strcat_custom(buf, global_sys.cpu_model);
  text_draw(fb, (uint32_t)(wx + 24), (uint32_t)y, buf, THEME_TEXT_SECONDARY, THEME_WINDOW_BG);
  y += 20;
  strcpy(buf, "Bellek: ");
  char ram_str[16];
  itoa((int)global_sys.ram_mb, ram_str);
  strcat_custom(buf, ram_str);
  strcat_custom(buf, " MB");
  text_draw(fb, (uint32_t)(wx + 24), (uint32_t)y, buf, THEME_TEXT_SECONDARY, THEME_WINDOW_BG);
}

static void draw_finder_window(const fb_t* fb, window_state_t* win) {
  window_draw(fb, win->x, win->y, win->width, win->height, "Finder");
  int wx = win->x, wy = win->y;
  int path_y = wy + 40;
  prim_rounded_rect(fb, wx + 16, path_y, win->width - 32, 24, 6, THEME_WINDOW_TITLE);
  text_draw(fb, (uint32_t)(wx + 24), (uint32_t)(path_y + 6), global_fb.path, THEME_ACCENT, THEME_WINDOW_TITLE);
  int list_y = path_y + 36;
  for (int i = 0; i < global_fb.item_count && i < 12; i++) {
    int y = list_y + i * 24;
    uint32_t row_bg = (i == 0) ? 0xFFE8E8EDu : THEME_WINDOW_BG;
    fb_fill_rect(fb, (uint32_t)(wx + 16), (uint32_t)y, (uint32_t)(win->width - 32), 22, row_bg);
    text_draw(fb, (uint32_t)(wx + 28), (uint32_t)(y + 4), global_fb.items[i], THEME_TEXT_PRIMARY, row_bg);
  }
}

static void draw_notepad_window(const fb_t* fb, window_state_t* win) {
  window_draw(fb, win->x, win->y, win->width, win->height, "TextEdit");
  int wx = win->x, wy = win->y;
  int bar_y = wy + 40;
  prim_rounded_rect(fb, wx + 16, bar_y, win->width - 32, 22, 4, THEME_WINDOW_TITLE);
  text_draw(fb, (uint32_t)(wx + 24), (uint32_t)(bar_y + 5), global_notepad.filename, THEME_TEXT_MUTED, THEME_WINDOW_TITLE);
  int text_y = bar_y + 32;
  int text_h = win->height - 100;
  fb_fill_rect(fb, (uint32_t)(wx + 16), (uint32_t)text_y, (uint32_t)(win->width - 32), (uint32_t)text_h, 0xFFFAFAFAu);
  if (global_notepad.content_len > 0) {
    int line = 0, col = 0;
    char line_buf[80] = {0};
    int bi = 0;
    for (int i = 0; i < global_notepad.content_len && line < 18; i++) {
      char c = global_notepad.content[i];
      if (c == '\n') {
        text_draw(fb, (uint32_t)(wx + 28), (uint32_t)(text_y + 10 + line * 16), line_buf, THEME_TEXT_PRIMARY, 0xFFFAFAFAu);
        memset(line_buf, 0, sizeof(line_buf));
        bi = 0;
        line++;
        col = 0;
      } else if (col < 75) {
        line_buf[bi++] = c;
        col++;
      }
    }
    if (bi > 0) {
      text_draw(fb, (uint32_t)(wx + 28), (uint32_t)(text_y + 10 + line * 16), line_buf, THEME_TEXT_PRIMARY, 0xFFFAFAFAu);
    }
  } else {
    text_draw(fb, (uint32_t)(wx + 28), (uint32_t)(text_y + 20), "Yazmak icin baslayiniz...", THEME_TEXT_MUTED, 0xFFFAFAFAu);
  }
}

static void draw_terminal_window(const fb_t* fb, window_state_t* win) {
  window_draw(fb, win->x, win->y, win->width, win->height, "Terminal");
  terminal_draw(fb, win->x, win->y, &global_terminal);
}

static void draw_desktop(const fb_t* fb, const mouse_state_t* m, int dock_hover) {
  gradient_vertical(fb, 0, 0, (int)fb->width, (int)fb->height, THEME_DESKTOP_TOP, THEME_DESKTOP_BOTTOM);
  menu_bar_draw(fb);
  dock_draw(fb, dock_hover);

  rect_t mac_icon = {80, 80, 64, 64};
  int mac_hover = pt_in(m->x, m->y, mac_icon);
  draw_computer_icon(fb, 80, 80, mac_hover);

  if (win_system.is_open) draw_system_window(fb, &win_system);
  if (win_finder.is_open) draw_finder_window(fb, &win_finder);
  if (win_notepad.is_open) draw_notepad_window(fb, &win_notepad);
  if (win_terminal.is_open) draw_terminal_window(fb, &win_terminal);

  draw_cursor(fb, m->x, m->y);
}

/* ============================================================================
   WINDOW MANAGEMENT
   ============================================================================ */

static rect_t title_rect(window_state_t* w) {
  return (rect_t){w->x, w->y, w->width, WINDOW_TITLE_HEIGHT};
}

static rect_t close_button_rect(window_state_t* w) {
  return (rect_t){w->x + 8, w->y + 6, 12, 12};
}

/* ============================================================================
   MAIN
   ============================================================================ */

__attribute__((noreturn)) void kmain(uint32_t mb2_magic, uint32_t mb2_info_ptr) {
  serial_init();
  serial_puts("[ZeXis] Baslatiliyor...\n");

  fb_t fb = {0};
  int found = mb2_find_framebuffer(mb2_info_ptr, &fb);

  uint32_t magic_ok = (mb2_magic == 0x36d76289u) || (mb2_magic == 0x36D70010u);
  if (!magic_ok || !found || !fb.addr || fb.bpp != 32) {
    vga_clear();
    vga_puts("ZeXis OS: 32bpp framebuffer gerekli\n");
    for (;;) __asm__ volatile("hlt");
  }

  idt_init();
  sti();

  uint32_t px = fb.width * fb.height;
  if (px > MAX_FB_W * MAX_FB_H) px = MAX_FB_W * MAX_FB_H;

  fb_t back_fb = fb;
  back_fb.addr = backbuffer;
  back_fb.pitch_bytes = fb.width * 4;

  init_system_info(&global_sys, mb2_info_ptr);
  init_file_browser(&global_fb);
  init_notepad(&global_notepad);
  terminal_init(&global_terminal);
  terminal_puts(&global_terminal, "ZeXis OS 1.0 Terminal\n");
  terminal_puts(&global_terminal, "Komutlar: help, clear, echo, version\n");
  terminal_puts(&global_terminal, "$ ");

  mouse_state_t m = {.x = (int)fb.width / 2, .y = (int)fb.height / 2, .buttons = 0};
  mouse_init();
  keyboard_init();

  /* Dock button rects */
  int dock_x = ((int)fb.width - (4 * 64 + 32)) / 2;
  int dock_y = (int)fb.height - 72 - 16;
  rect_t btn_finder = {dock_x + 16, dock_y + 12, 48, 48};
  rect_t btn_notepad = {dock_x + 80, dock_y + 12, 48, 48};
  rect_t btn_terminal = {dock_x + 144, dock_y + 12, 48, 48};
  rect_t btn_system = {dock_x + 208, dock_y + 12, 48, 48};

  int last_x = -1, last_y = -1, last_hover = -1;
  uint8_t last_btn = 0;
  int dragging = -1;
  uint32_t frame_counter = 0;

  /* ========== MAIN LOOP ========== */
  for (;;) {
    if (should_exit) break;

    frame_counter++;
    if (frame_counter % 60 == 0) uptime_seconds++;

    (void)mouse_poll(&m, (int)fb.width, (int)fb.height);

    /* KEYBOARD INPUT */
    while (keyboard_available()) {
      int ch = keyboard_read();
      if (ch == 0x1B || ch == 'q' || ch == 'Q') {
        should_exit = 1;
        break;
      }
      
      if (win_terminal.is_open) {
        if (ch == '\n') {
          terminal_putchar(&global_terminal, '\n');
          term_input.input[term_input.cursor_pos] = 0;
          if (term_input.cursor_pos > 0) {
            terminal_execute(&global_terminal, term_input.input);
            terminal_puts(&global_terminal, "\n$ ");
          }
          term_input.cursor_pos = 0;
          term_input.input_len = 0;
          term_input.input[0] = 0;
        } else if (ch == '\b') {
          if (term_input.cursor_pos > 0) {
            term_input.cursor_pos--;
            term_input.input[term_input.cursor_pos] = 0;
            terminal_putchar(&global_terminal, '\b');
          }
        } else if (ch >= 32 && ch < 127 && term_input.cursor_pos < 255) {
          term_input.input[term_input.cursor_pos] = ch;
          term_input.cursor_pos++;
          term_input.input[term_input.cursor_pos] = 0;
          terminal_putchar(&global_terminal, (char)ch);
        }
      } else if (win_notepad.is_open) {
        if (ch == '\b' && global_notepad.content_len > 0) {
          global_notepad.content[--global_notepad.content_len] = '\0';
        } else if (ch == '\n' && global_notepad.content_len < 4095) {
          global_notepad.content[global_notepad.content_len++] = '\n';
          global_notepad.content[global_notepad.content_len] = '\0';
        } else if (ch >= 32 && ch < 127 && global_notepad.content_len < 4095) {
          global_notepad.content[global_notepad.content_len++] = (char)ch;
          global_notepad.content[global_notepad.content_len] = '\0';
        }
      }
    }

    /* DOCK HIT TEST */
    int h = -1;
    if (pt_in(m.x, m.y, btn_finder)) h = 0;
    else if (pt_in(m.x, m.y, btn_notepad)) h = 1;
    else if (pt_in(m.x, m.y, btn_terminal)) h = 2;
    else if (pt_in(m.x, m.y, btn_system)) h = 3;

    /* MOUSE CLICK */
    if ((m.buttons & 1) && !(last_btn & 1)) {
      if (h == 0) { win_finder.is_open = 1; win_finder.x = ((int)fb.width - win_finder.width) / 2; win_finder.y = 80; }
      else if (h == 1) { win_notepad.is_open = 1; win_notepad.x = ((int)fb.width - win_notepad.width) / 2; win_notepad.y = 80; }
      else if (h == 2) { win_terminal.is_open = 1; win_terminal.x = ((int)fb.width - win_terminal.width) / 2; win_terminal.y = 80; }
      else if (h == 3) { win_system.is_open = 1; win_system.x = ((int)fb.width - win_system.width) / 2; win_system.y = 80; }

      /* Window dragging */
      if (win_system.is_open && pt_in(m.x, m.y, title_rect(&win_system))) {
        dragging = 1;
        win_system.drag_offset_x = m.x - win_system.x;
        win_system.drag_offset_y = m.y - win_system.y;
      }
      if (win_system.is_open && pt_in(m.x, m.y, close_button_rect(&win_system))) win_system.is_open = 0;

      if (win_finder.is_open && pt_in(m.x, m.y, title_rect(&win_finder))) {
        dragging = 2;
        win_finder.drag_offset_x = m.x - win_finder.x;
        win_finder.drag_offset_y = m.y - win_finder.y;
      }
      if (win_finder.is_open && pt_in(m.x, m.y, close_button_rect(&win_finder))) win_finder.is_open = 0;

      if (win_notepad.is_open && pt_in(m.x, m.y, title_rect(&win_notepad))) {
        dragging = 3;
        win_notepad.drag_offset_x = m.x - win_notepad.x;
        win_notepad.drag_offset_y = m.y - win_notepad.y;
      }
      if (win_notepad.is_open && pt_in(m.x, m.y, close_button_rect(&win_notepad))) win_notepad.is_open = 0;

      if (win_terminal.is_open && pt_in(m.x, m.y, title_rect(&win_terminal))) {
        dragging = 4;
        win_terminal.drag_offset_x = m.x - win_terminal.x;
        win_terminal.drag_offset_y = m.y - win_terminal.y;
      }
      if (win_terminal.is_open && pt_in(m.x, m.y, close_button_rect(&win_terminal))) win_terminal.is_open = 0;
    }
    if (!(m.buttons & 1)) dragging = -1;

    /* Window dragging update */
    if (dragging == 1) { win_system.x = m.x - win_system.drag_offset_x; win_system.y = m.y - win_system.drag_offset_y; }
    if (dragging == 2) { win_finder.x = m.x - win_finder.drag_offset_x; win_finder.y = m.y - win_finder.drag_offset_y; }
    if (dragging == 3) { win_notepad.x = m.x - win_notepad.drag_offset_x; win_notepad.y = m.y - win_notepad.drag_offset_y; }
    if (dragging == 4) { win_terminal.x = m.x - win_terminal.drag_offset_x; win_terminal.y = m.y - win_terminal.drag_offset_y; }

    /* RENDERING */
    int need_redraw = (m.x != last_x || m.y != last_y || h != last_hover || dragging >= 0 || frame_counter % 60 == 0);
    if (need_redraw) {
      draw_desktop(&back_fb, &m, h);
      for (uint32_t yy = 0; yy < fb.height; yy++) {
        uint32_t* dst = (uint32_t*)((uint8_t*)fb.addr + yy * fb.pitch_bytes);
        uint32_t* src = backbuffer + yy * fb.width;
        for (uint32_t xx = 0; xx < fb.width; xx++) dst[xx] = src[xx];
      }
      last_x = m.x;
      last_y = m.y;
      last_hover = h;
    }
    last_btn = m.buttons;
  }

  cli();
  vga_clear();
  vga_puts("ZeXis OS kapaniyor...\n");
  for (;;) __asm__ volatile("hlt");
}