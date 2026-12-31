#include "chip8.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#define WIDTH 1280
#define HEIGHT 640

int main(int argc, char **argv) {
  if (argc < 2) {
    printf("ERROR: Mention the filename in the format %s <file-name>\n",
           argv[0]);
    return -1;
  }

  printf("The file is : %s\n", argv[1]);
  if (SDL_Init(SDL_INIT_EVERYTHING) < 0) {
    printf("SDL was not initialised properly, try again\n");
    return -1;
  }

  SDL_Window *window =
      SDL_CreateWindow("Chip8", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                       WIDTH, HEIGHT, 0);

  SDL_Renderer *renderer = SDL_CreateRenderer(
      window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

  SDL_Rect pixel;
  pixel.w = 20;
  pixel.h = 20;
  SDL_Surface *surface = SDL_CreateRGBSurface(0, 1, 1, 32, 0, 0, 0, 0);
  SDL_FillRect(surface, NULL, SDL_MapRGB(surface->format, 255, 255, 255));
  SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
  SDL_FreeSurface(surface);
  int run = 1;

  Chip8 chip8;
  Timer time;      // 60hz Clock
  Timer cpu_timer; // CPU Timer
  Timer Frames;    // FPS Timer
  init_chip8(&chip8, &cpu_timer);
  init_timer(&time);
  init_timer(&Frames);
  load_mem(argv[1], &chip8);
  SDL_Event event;
  while (run) {
    while (SDL_PollEvent(&event)) {
      if (event.type == SDL_QUIT)
        run = 0;
      input(&chip8, &event);
    }
    emulate(&chip8, &cpu_timer);
    update_timers(&chip8, &time);
    Render(&Frames, chip8.display, texture, &pixel, renderer);
  }
  printf("Hello World\n");
  SDL_DestroyTexture(texture);
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
}