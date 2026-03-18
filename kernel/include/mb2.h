#pragma once

#include <stdint.h>

#define MB2_BOOTLOADER_MAGIC 0x36d76289u

typedef struct {
  uint32_t total_size;
  uint32_t reserved;
} __attribute__((packed)) mb2_info_t;

typedef struct {
  uint32_t type;
  uint32_t size;
} __attribute__((packed)) mb2_tag_t;

enum {
  MB2_TAG_TYPE_END = 0,
  MB2_TAG_TYPE_FRAMEBUFFER = 8,
};

typedef struct {
  uint32_t type;
  uint32_t size;
  uint64_t framebuffer_addr;
  uint32_t framebuffer_pitch;
  uint32_t framebuffer_width;
  uint32_t framebuffer_height;
  uint8_t framebuffer_bpp;
  uint8_t framebuffer_type;
  uint16_t reserved;
} __attribute__((packed)) mb2_tag_framebuffer_t;

