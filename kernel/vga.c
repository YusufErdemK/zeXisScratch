#include "kernel/include/vga.h"

static volatile uint16_t* const VGA = (uint16_t*)(uintptr_t)0xB8000;
static uint8_t row = 0;
static uint8_t col = 0;
static uint8_t attr = 0x0F;

static void putc(char c) {
  if (c == '\n') {
    col = 0;
    if (row < 24) row++;
    return;
  }
  VGA[(uint16_t)row * 80u + (uint16_t)col] = (uint16_t)attr << 8 | (uint8_t)c;
  col++;
  if (col >= 80) {
    col = 0;
    if (row < 24) row++;
  }
}

void vga_clear(void) {
  row = 0;
  col = 0;
  for (uint32_t i = 0; i < 80u * 25u; i++) VGA[i] = (uint16_t)attr << 8 | ' ';
}

void vga_puts(const char* s) {
  for (; *s; s++) putc(*s);
}

void vga_put_hex(uint32_t v) {
  static const char* hex = "0123456789ABCDEF";
  vga_puts("0x");
  for (int i = 7; i >= 0; i--) putc(hex[(v >> (i * 4)) & 0xF]);
}

