#include <SDL3/SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "framelib.h"

constexpr uint16_t WIDTH = 320;
constexpr uint16_t HEIGHT = 200;

// `static` keeps this out of the global symbol table: nothing outside this
// file touches it, and framelib takes the buffer as a parameter precisely so
// it never has to know about this array.
//
// WIDTH and HEIGHT being `constexpr` rather than `const` is what makes this a
// plain array. With `const uint16_t` the size would not be a constant
// expression, and at file scope that is not a VLA -- it is a hard error.
static uint32_t framebuffer[WIDTH * HEIGHT];

int main(void) {
  SDL_Window *window;
  SDL_Renderer *renderer;
  SDL_Texture *texture;
  SDL_Event event;

  const double target_frame = 1.0 / 60.0;

  // SDL3 returns true on success (SDL2 returned 0), so this test is negated.
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    fprintf(stderr, "SDL_Init failed: %s \n", SDL_GetError());

    return EXIT_FAILURE;
  }

  window = SDL_CreateWindow("Testing sdl3", WIDTH * 4, HEIGHT * 4, 0);
  if (window == nullptr) {
    fprintf(stderr, "SDL_CreateWindow failed: %s \n", SDL_GetError());
    SDL_Quit();

    return EXIT_FAILURE;
  }

  renderer = SDL_CreateRenderer(window, nullptr);
  if (renderer == nullptr) {
    fprintf(stderr, "SDL_CreateRenderer failed: %s \n", SDL_GetError());
    SDL_DestroyWindow(window);
    SDL_Quit();

    return EXIT_FAILURE;
  }

  texture = SDL_CreateTexture(
      renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, WIDTH, HEIGHT
  );
  if (texture == nullptr) {
    fprintf(stderr, "SDL_CreateTexture failed: %s \n", SDL_GetError());
    // Renderer before window: the renderer holds a reference to the window it
    // was created for, so tearing the window down first leaves it dangling.
    // The successful path at the bottom already does it in this order.
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return EXIT_FAILURE;
  }

  SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);

  bool is_running = true;

  // the main loop
  while (is_running) {
    uint64_t start = SDL_GetPerformanceCounter();

    // poll the events
    while (SDL_PollEvent(&event)) {
      if (event.type == SDL_EVENT_QUIT) {
        is_running = false;
      }
    }

    fb_clear(framebuffer, WIDTH * HEIGHT, 0xFFFFFF);

    // here we can manipulate our framebuffer array as we wish
    for (uint16_t i = 0; i < WIDTH; i++) {
      for (uint16_t j = 0; j < HEIGHT; j++) {
        if (i % 5 == 0) {
          fb_put_pixel(framebuffer, WIDTH, i, j, 0x00FFFF);
        }
      }
    }

    // copy the content of the framebuffer to the texture
    SDL_UpdateTexture(texture, nullptr, framebuffer, WIDTH * sizeof(uint32_t));

    // display the window and the renderer
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, texture, nullptr, nullptr);
    SDL_RenderPresent(renderer);

    uint64_t end = SDL_GetPerformanceCounter();

    double elapsed = (double)(end - start) / (double)SDL_GetPerformanceFrequency();

    // Cap the frame rate.
    //
    // SDL_Delay takes whole milliseconds, so passing it a double both loses
    // the fraction silently (-Wconversion flags it) and quantises the wait:
    // at 60 Hz the 16.67 ms budget rounds to 16 or 17 and the frame time
    // visibly jitters. SDL_DelayPrecise works in nanoseconds and spins for the
    // last stretch instead of handing the remainder back to the scheduler.
    const double remaining = target_frame - elapsed;
    if (remaining > 0.0) {
      SDL_DelayPrecise((Uint64)(remaining * 1e9));
    }
  }

  SDL_DestroyTexture(texture);
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();

  return EXIT_SUCCESS;
}
