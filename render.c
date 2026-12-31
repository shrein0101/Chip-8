#include "chip8.h"
#include <SDL2/SDL.h>
#include <stdint.h>
#include <stdlib.h>
#define FRAME_RATE 60.00
void Render_Frame(uint8_t display[][64], SDL_Texture *texture, SDL_Rect *pixel,
                  SDL_Renderer *renderer) {

  SDL_RenderClear(renderer);
  for (int i = 0; i < 32; i++) {
    for (int j = 0; j < 64; j++) {
      pixel->x = j * pixel->w;
      pixel->y = i * pixel->h;
      if (display[i][j] == 1)
        SDL_RenderCopy(renderer, texture, NULL, pixel);
    }
  }
  SDL_RenderPresent(renderer);
}
void Render(Timer *frame_timer, uint8_t display[][64], SDL_Texture *texture,
            SDL_Rect *rect, SDL_Renderer *renderer) {
  double step = 1.0 / FRAME_RATE;
  uint64_t current = SDL_GetPerformanceCounter();
  double delta =
      (double)(current - frame_timer->previous) / frame_timer->frequency;
  frame_timer->accumulator += delta;
  frame_timer->previous = current;
  if (frame_timer->accumulator >= step) {
    Render_Frame(display, texture, rect, renderer);
    frame_timer->accumulator -= step;
  }
}