#pragma once

/**
 * \file framelib.h
 *
 * A tiny software renderer for a linear 32-bit framebuffer.
 *
 * A framebuffer here is nothing more than a flat array of uint32_t, one
 * element per pixel, stored row by row starting at the top-left corner. The
 * pixel at (x, y) therefore lives at:
 *
 * ```
 * index = y * width + x
 * ```
 *
 * Colors are packed as 0xRRGGBB in the low 24 bits, which matches the
 * SDL_PIXELFORMAT_XRGB8888 texture the buffer is uploaded to each frame. The
 * top 8 bits are ignored.
 *
 * Nothing here knows about SDL. These functions only write into memory the
 * caller owns, which keeps the drawing code independent of the window layer
 * and testable on its own.
 */

// uint32_t/uint16_t are defined by <stdint.h>. They currently also arrive via
// <stdlib.h> on macOS, but that is an SDK accident, not guaranteed by C.
#include <stdint.h>

/**
 * Write a single pixel into the framebuffer.
 *
 * The origin is the top-left corner, with x growing to the right and y
 * growing downwards.
 *
 * No bounds checking is performed. An \p x greater than or equal to
 * \p frame_buffer_width silently wraps onto the following row, and a \p y
 * past the last row writes beyond the end of the array, which is undefined
 * behavior. Keeping the coordinates in range is the caller's job.
 *
 * \param frame_buffer the framebuffer to draw into.
 * \param frame_buffer_width the width of the framebuffer in pixels, used to
 *                           turn (x, y) into a linear index.
 * \param x the horizontal position, from 0 to frame_buffer_width - 1.
 * \param y the vertical position, from 0 to the buffer's height - 1.
 * \param color the pixel value, packed as 0xRRGGBB.
 *
 * \sa fb_clear
 */
void fb_put_pixel(
    uint32_t frame_buffer[],
    const uint16_t frame_buffer_width,
    const uint16_t x,
    const uint16_t y,
    const uint32_t color
);

/**
 * Fill the entire framebuffer with a single color.
 *
 * Normally called once at the top of each frame to erase the previous one.
 * Without it, whatever was drawn last frame stays on screen and new drawing
 * accumulates on top of it.
 *
 * \param frame_buffer the framebuffer to fill.
 * \param frame_buffer_size the total number of pixels, that is width * height.
 *                          This is a pixel count, not a size in bytes.
 * \param color the pixel value, packed as 0xRRGGBB.
 *
 * \sa fb_put_pixel
 */
void fb_clear(
    uint32_t frame_buffer[],
    const uint32_t frame_buffer_size,
    const uint32_t color
);
