#pragma once

#include <stdint.h>
#include "graphics/include/fb.h"

#define TERM_WIDTH 120
#define TERM_HEIGHT 40
#define TERM_ROWS 30
#define TERM_COLS 100

typedef struct {
  char buffer[TERM_ROWS][TERM_COLS];
  int cursor_row;
  int cursor_col;
  int scroll_top;
} terminal_t;

typedef struct {
  char input[256];
  int input_len;
  int cursor_pos;
} term_input_t;

void terminal_init(terminal_t* term);
void terminal_clear(terminal_t* term);
void terminal_putchar(terminal_t* term, char c);
void terminal_puts(terminal_t* term, const char* s);
void terminal_draw(const fb_t* fb, int wx, int wy, terminal_t* term);
int terminal_execute(terminal_t* term, const char* cmd);
void terminal_input_handle(term_input_t* input, char ch);
