#pragma once

// uint32_t/uint16_t are defined by <stdint.h>. They currently also arrive via
// <stdlib.h> on macOS, but that is an SDK accident, not guaranteed by C.
#include <stdint.h>

void put_pixel(
    uint32_t frame_buffer[],
    const uint16_t frame_buffer_width,
    const uint16_t x,
    const uint16_t y,
    const uint32_t color
);
