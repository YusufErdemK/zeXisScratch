#pragma once

#include <stdint.h>

typedef struct {
  int x;
  int y;
  uint8_t buttons;
} mouse_state_t;

void mouse_init(void);
int mouse_poll(mouse_state_t* m, int max_w, int max_h);

