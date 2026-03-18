#include "drivers/include/mouse.h"
#include "kernel/include/io.h"

#define PS2_STATUS 0x64
#define PS2_CMD    0x64
#define PS2_DATA   0x60

static int ps2_wait_input_full(void) {
  for (uint32_t i = 0; i < 100000; i++) {
    if (inb(PS2_STATUS) & 0x01) return 1;
  }
  return 0;
}

static int ps2_wait_output_empty(void) {
  for (uint32_t i = 0; i < 100000; i++) {
    if ((inb(PS2_STATUS) & 0x02) == 0) return 1;
  }
  return 0;
}

static void ps2_write_cmd(uint8_t cmd) {
  ps2_wait_output_empty();
  outb(PS2_CMD, cmd);
  io_wait();
}

static void ps2_write_data(uint8_t data) {
  ps2_wait_output_empty();
  outb(PS2_DATA, data);
  io_wait();
}

static uint8_t ps2_read_data(void) {
  ps2_wait_input_full();
  return inb(PS2_DATA);
}

static void mouse_write(uint8_t data) {
  ps2_write_cmd(0xD4);
  ps2_write_data(data);
}

static uint8_t mouse_read(void) { return ps2_read_data(); }

void mouse_init(void) {
  // Enable auxiliary device
  ps2_write_cmd(0xA8);

  // Read controller config
  ps2_write_cmd(0x20);
  uint8_t status = ps2_read_data();
  status |= 0x02; // IRQ12 enable
  status |= 0x20; // mouse clock enable
  ps2_write_cmd(0x60);
  ps2_write_data(status);

  // Defaults
  mouse_write(0xF6);
  (void)mouse_read();

  // Enable streaming
  mouse_write(0xF4);
  (void)mouse_read();
}

static int mouse_poll_packet(uint8_t out[3]) {
  for (uint32_t spins = 0; spins < 2000; spins++) {
    uint8_t st = inb(PS2_STATUS);
    if ((st & 0x01) && (st & 0x20)) {
      uint8_t b = inb(PS2_DATA);
      if ((b & 0x08) == 0) continue; // sync
      out[0] = b;
      for (int i = 1; i < 3; i++) {
        while (1) {
          st = inb(PS2_STATUS);
          if ((st & 0x01) && (st & 0x20)) break;
        }
        out[i] = inb(PS2_DATA);
      }
      return 1;
    }
  }
  return 0;
}

int mouse_poll(mouse_state_t* m, int max_w, int max_h) {
  uint8_t p[3];
  if (!mouse_poll_packet(p)) return 0;
  int dx = (int8_t)p[1];
  int dy = (int8_t)p[2];
  m->x += dx;
  m->y -= dy;
  if (m->x < 0) m->x = 0;
  if (m->y < 0) m->y = 0;
  if (m->x >= max_w) m->x = max_w - 1;
  if (m->y >= max_h) m->y = max_h - 1;
  m->buttons = p[0] & 0x07;
  return 1;
}

