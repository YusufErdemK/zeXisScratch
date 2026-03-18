#include "drivers/include/keyboard.h"
#include "kernel/include/io.h"

keyboard_buffer_t kb_buffer = {0};

/* Simple PS/2 scancode to ASCII map (US layout, no shift) */
static const char scancode_map[128] = {
  0,    0x1B, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', 0x08, '\t',
  'q',  'w',  'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n', 0, 'a', 's',
  'd',  'f',  'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0, '\\', 'z', 'x', 'c', 'v',
  'b',  'n',  'm', ',', '.', '/', 0, '*', 0, ' ', 0, 0, 0, 0, 0, 0,
  0,    0,    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
  0,    0,    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
  0,    0,    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
  0,    0,    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0
};

void keyboard_init(void) {
  kb_buffer.head = 0;
  kb_buffer.tail = 0;
  kb_buffer.count = 0;
}

void keyboard_handler(uint8_t scancode) {
  /* Ignore key releases (bit 7 set) */
  if (scancode & 0x80) return;

  /* Get ASCII from scancode map */
  char c = scancode_map[scancode];
  if (c == 0) return;

  /* Add to circular buffer */
  if (kb_buffer.count < KEYBOARD_BUFFER_SIZE) {
    kb_buffer.buffer[kb_buffer.tail] = c;
    kb_buffer.tail = (kb_buffer.tail + 1) % KEYBOARD_BUFFER_SIZE;
    kb_buffer.count++;
  }
}

int keyboard_available(void) {
  return kb_buffer.count > 0;
}

int keyboard_read(void) {
  if (kb_buffer.count == 0) return -1;
  
  char c = kb_buffer.buffer[kb_buffer.head];
  kb_buffer.head = (kb_buffer.head + 1) % KEYBOARD_BUFFER_SIZE;
  kb_buffer.count--;
  
  return (int)(unsigned char)c;
}
