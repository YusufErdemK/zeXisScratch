#pragma once

#include <stdint.h>

void vga_clear(void);
void vga_puts(const char* s);
void vga_put_hex(uint32_t v);

