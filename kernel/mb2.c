#include "kernel/include/mb2.h"
#include "graphics/include/fb.h"

int mb2_find_framebuffer(uint32_t mb2_info_ptr, fb_t* out) {
  const mb2_info_t* info = (const mb2_info_t*)(uintptr_t)mb2_info_ptr;
  const uint8_t* p = (const uint8_t*)info + 8;
  const uint8_t* end = (const uint8_t*)info + info->total_size;

  while (p < end) {
    const mb2_tag_t* tag = (const mb2_tag_t*)p;
    if (tag->type == MB2_TAG_TYPE_END) break;
    if (tag->type == MB2_TAG_TYPE_FRAMEBUFFER) {
      const mb2_tag_framebuffer_t* fb = (const mb2_tag_framebuffer_t*)tag;
      fb_init(out, (uint32_t)fb->framebuffer_addr, fb->framebuffer_width, fb->framebuffer_height,
              fb->framebuffer_pitch, fb->framebuffer_bpp);
      return 1;
    }
    p += (tag->size + 7u) & ~7u;
  }
  return 0;
}

