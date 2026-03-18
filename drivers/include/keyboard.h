#pragma once

#include <stdint.h>

#define KEYBOARD_BUFFER_SIZE 256

typedef struct {
  char buffer[KEYBOARD_BUFFER_SIZE];
  uint16_t head;
  uint16_t tail;
  uint16_t count;
} keyboard_buffer_t;

extern keyboard_buffer_t kb_buffer;

void keyboard_init(void);
int keyboard_read(void);
int keyboard_available(void);
void keyboard_handler(uint8_t scancode);
