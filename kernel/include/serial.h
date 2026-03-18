#pragma once

#include <stdint.h>

void serial_init(void);
void serial_puts(const char* s);
void serial_put_hex(uint32_t v);
