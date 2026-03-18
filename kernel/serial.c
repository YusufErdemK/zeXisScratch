#include "kernel/include/serial.h"
#include "kernel/include/io.h"

#define COM1 0x3F8

static int serial_ready(void) {
  return (inb(COM1 + 5) & 0x20) != 0;
}

void serial_init(void) {
  outb(COM1 + 1, 0);
  outb(COM1 + 3, 0x80);
  outb(COM1 + 0, 0x03);
  outb(COM1 + 1, 0);
  outb(COM1 + 3, 0x03);
  outb(COM1 + 2, 0xC7);
  outb(COM1 + 4, 0x0B);
}

void serial_puts(const char* s) {
  for (; *s; s++) {
    while (!serial_ready()) {}
    outb(COM1, (uint8_t)*s);
  }
}

void serial_put_hex(uint32_t v) {
  const char* h = "0123456789ABCDEF";
  serial_puts("0x");
  for (int i = 7; i >= 0; i--) {
    char c[2] = { h[(v >> (i * 4)) & 0xF], 0 };
    serial_puts(c);
  }
}
