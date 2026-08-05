// Including our own header first makes the compiler check the definition below
// against the declaration. Without it, a mismatch would go unnoticed.
#include "framelib.h"

void put_pixel(
    uint32_t frame_buffer[],
    const uint16_t frame_buffer_width,
    const uint16_t x,
    const uint16_t y,
    const uint32_t color
) {
  frame_buffer[frame_buffer_width * y + x] = color;
}
