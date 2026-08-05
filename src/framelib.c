/**
 * \file framelib.c
 *
 * Implementation of the framebuffer drawing primitives.
 *
 * The API contract for these functions lives in framelib.h; the comments here
 * only explain how each one works, not what it does.
 */

// Including our own header first makes the compiler check the definitions
// below against the declarations. Without it, a mismatch would go unnoticed.
#include "framelib.h"

void fb_put_pixel(
    uint32_t frame_buffer[],
    const uint16_t frame_buffer_width,
    const uint16_t x,
    const uint16_t y,
    const uint32_t color
) {
  // Rows are stored back to back with no padding, so row y begins at
  // y * frame_buffer_width and x is the offset within that row.
  frame_buffer[frame_buffer_width * y + x] = color;
}

void fb_clear(
    uint32_t frame_buffer[],
    const uint32_t frame_buffer_size,
    const uint32_t color
) {
  // The counter has to be at least as wide as frame_buffer_size. A uint16_t
  // would wrap back to 0 at 65535 and never reach a larger size, looping
  // forever instead of terminating.
  for (uint32_t i = 0; i < frame_buffer_size; i++) {
    frame_buffer[i] = color;
  }
}
