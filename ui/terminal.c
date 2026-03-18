#include "ui/include/terminal.h"
#include "graphics/include/text.h"
#include "graphics/include/theme.h"
#include "graphics/include/primitives.h"
#include "kernel/include/serial.h"
#include <string.h>

void terminal_init(terminal_t* term) {
  memset(term, 0, sizeof(terminal_t));
  term->cursor_row = 0;
  term->cursor_col = 0;
  term->scroll_top = 0;
}

void terminal_clear(terminal_t* term) {
  memset(term->buffer, 0, sizeof(term->buffer));
  term->cursor_row = 0;
  term->cursor_col = 0;
}

void terminal_putchar(terminal_t* term, char c) {
  if (c == '\n') {
    term->cursor_row++;
    term->cursor_col = 0;
    if (term->cursor_row >= TERM_ROWS) {
      term->cursor_row = TERM_ROWS - 1;
      for (int i = 0; i < TERM_ROWS - 1; i++) {
        memcpy(term->buffer[i], term->buffer[i+1], TERM_COLS);
      }
      memset(term->buffer[TERM_ROWS-1], 0, TERM_COLS);
    }
  } else if (c == '\b') {
    if (term->cursor_col > 0) {
      term->cursor_col--;
      term->buffer[term->cursor_row][term->cursor_col] = 0;
    }
  } else if (c >= 32 && c < 127) {
    if (term->cursor_col < TERM_COLS - 1) {
      term->buffer[term->cursor_row][term->cursor_col] = c;
      term->cursor_col++;
    }
  }
}

void terminal_puts(terminal_t* term, const char* s) {
  for (; *s; s++) {
    terminal_putchar(term, *s);
  }
}

void terminal_draw(const fb_t* fb, int wx, int wy, terminal_t* term) {
  int char_w = 8;
  int char_h = 10;
  int win_h = 350;
  int visible_rows = 20;
  
  /* Background */
  fb_fill_rect(fb, (uint32_t)(wx + 16), (uint32_t)(wy + 50), 
               (uint32_t)768, (uint32_t)win_h, THEME_TERM_BG);
  
  /* Draw text - very simple */
  for (int r = 0; r < visible_rows && r < TERM_ROWS; r++) {
    for (int c = 0; c < 80 && c < TERM_COLS; c++) {
      char ch = term->buffer[r][c];
      if (ch >= 32 && ch < 127) {
        int px = wx + 24 + c * char_w;
        int py = wy + 60 + r * char_h;
        text_draw_char(fb, (uint32_t)px, (uint32_t)py, ch, THEME_TERM_FG, THEME_TERM_BG);
      }
    }
  }
  
  /* Cursor */
  if (term->cursor_row < visible_rows && term->cursor_col < 80) {
    int cursor_x = wx + 24 + term->cursor_col * char_w;
    int cursor_y = wy + 60 + term->cursor_row * char_h;
    fb_put_px(fb, (uint32_t)cursor_x, (uint32_t)cursor_y, THEME_TERM_CURSOR);
    fb_put_px(fb, (uint32_t)(cursor_x+1), (uint32_t)cursor_y, THEME_TERM_CURSOR);
  }
}

int terminal_execute(terminal_t* term, const char* cmd) {
  if (cmd[0] == 'c' && cmd[1] == 'l' && cmd[2] == 'e' && cmd[3] == 'a' && cmd[4] == 'r' && cmd[5] == 0) {
    terminal_clear(term);
    return 0;
  } else if (cmd[0] == 'h' && cmd[1] == 'e' && cmd[2] == 'l' && cmd[3] == 'p' && cmd[4] == 0) {
    terminal_puts(term, "Komutlar: help, clear, echo, version\n");
    return 0;
  } else if (cmd[0] == 'e' && cmd[1] == 'c' && cmd[2] == 'h' && cmd[3] == 'o' && cmd[4] == ' ') {
    terminal_puts(term, cmd + 5);
    terminal_putchar(term, '\n');
    return 0;
  } else if (cmd[0] == 'v' && cmd[1] == 'e' && cmd[2] == 'r' && cmd[3] == 's' && cmd[4] == 'i' && cmd[5] == 'o' && cmd[6] == 'n' && cmd[7] == 0) {
    terminal_puts(term, "ZeXis OS 1.0\n");
    return 0;
  } else {
    terminal_puts(term, "Komut bulunamadi\n");
    return -1;
  }
}

void terminal_input_handle(term_input_t* input, char ch) {
  if (ch == '\b') {
    if (input->cursor_pos > 0) {
      input->cursor_pos--;
      input->input_len--;
      input->input[input->cursor_pos] = 0;
    }
  } else if (ch == '\n') {
    input->input[input->cursor_pos] = 0;
  } else if (ch >= 32 && ch < 127 && input->cursor_pos < 255) {
    input->input[input->cursor_pos] = ch;
    input->cursor_pos++;
    input->input_len = input->cursor_pos;
  }
}
