#include "chip8.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#define FONT_START 0x50
#define CLOCK_SPEED 700.0

unsigned char fontset[80] = {
    0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
    0x20, 0x60, 0x20, 0x20, 0x70, // 1
    0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
    0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
    0x90, 0x90, 0xF0, 0x10, 0x10, // 4
    0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
    0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
    0xF0, 0x10, 0x20, 0x40, 0x40, // 7
    0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
    0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
    0xF0, 0x90, 0xF0, 0x90, 0x90, // A
    0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
    0xF0, 0x80, 0x80, 0x80, 0xF0, // C
    0xE0, 0x90, 0x90, 0x90, 0xE0, // D
    0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
    0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};

void init_timer(Timer *time) {
  time->previous = SDL_GetPerformanceCounter();
  time->frequency = SDL_GetPerformanceFrequency();
  time->accumulator = 0.0;
}
void init_chip8(Chip8 *chip, Timer *cpu_timer) {
  *chip = (Chip8){0};
  memcpy(chip->memory + FONT_START, fontset, sizeof(fontset));
  chip->pc = 0x200;
  srand(time(NULL));
  init_timer(cpu_timer);
}

void load_mem(const char *file, Chip8 *chip) {
  FILE *f = fopen(file, "rb");
  if (f == NULL) {
    printf("ERROR: The file could not be open\n");
    return;
  }
  fseek(f, 0, SEEK_END);
  unsigned long size = ftell(f);
  chip->rom_end = 0x200 + size;
  fseek(f, 0, SEEK_SET);
  if (size > sizeof(chip->memory) - 0x200) {
    printf("The ROM is too big\n");
    fclose(f);
    return;
  }
  fread(chip->memory + 0x200, 1, size, f);
  fclose(f);
}

uint8_t random_byte() { return rand() % 256; }

uint8_t keypress(int in) {
  switch (in) {

  case SDLK_1:
    return 0x1;
  case SDLK_2:
    return 0x2;
  case SDLK_3:
    return 0x3;
  case SDLK_4:
    return 0xC;
  case SDLK_q:
    return 0x4;
  case SDLK_w:
    return 0x5;
  case SDLK_e:
    return 0x6;
  case SDLK_r:
    return 0xD;
  case SDLK_a:
    return 0x7;
  case SDLK_s:
    return 0x8;
  case SDLK_d:
    return 0x9;
  case SDLK_f:
    return 0xE;
  case SDLK_z:
    return 0xA;
  case SDLK_x:
    return 0x0;
  case SDLK_c:
    return 0xB;
  case SDLK_v:
    return 0xF;
  default:
    return 0xFF;
  }
}

void input(Chip8 *chip, SDL_Event *event) {
  if (event->type != SDL_KEYUP && event->type != SDL_KEYDOWN)
    return;
  uint8_t key = keypress(event->key.keysym.sym);
  if (key == 0xFF)
    return;
  if (event->type == SDL_KEYDOWN) {
    chip->keypad[key] = 1;
    chip->last_key = key;
    chip->keypressed = true;
  } else if (event->type == SDL_KEYUP) {
    chip->keypad[key] = 0;
  }
}

void update_timers(Chip8 *chip, Timer *time) {

  const double step = 1.0 / 60.0;
  uint64_t current = SDL_GetPerformanceCounter();

  // Difference between current and previous timenstance divided by frequency
  double delta = (double)(current - time->previous) / time->frequency;

  time->accumulator += delta;
  time->previous = current;

  while (time->accumulator >= step) {
    if (chip->delay_timer > 0) {
      chip->delay_timer--;
    }
    if (chip->sound_timer > 0) {
      chip->sound_timer--;
    }
    time->accumulator -= step;
  }
}

void chip8_cycle(Chip8 *chip) {

  int running = chip->pc + 1 < chip->rom_end;
  if (!running)
    return;

  uint16_t op = chip->memory[chip->pc] << 8 | chip->memory[chip->pc + 1];
  chip->pc += 2;
  uint8_t instruction = (op & 0xF000) >> 12;
  uint8_t X = (op & 0x0F00) >> 8;
  uint8_t Y = (op & 0x00F0) >> 4;
  uint8_t N = op & 0x000F;
  uint8_t NN = op & 0x00FF;
  uint16_t NNN = op & 0x0FFF;

  switch (instruction) {
  case 0x0:
    if (op == 0x00EE) {
      chip->sp--;
      chip->pc = chip->stack[chip->sp];
    } else if (op == 0x00E0) {
      memset(chip->display, 0, sizeof(chip->display));
    }
    break;

  case 0x1:
    chip->pc = NNN;
    break;

  case 0x2:
    chip->stack[chip->sp] = chip->pc;
    chip->sp++;
    chip->pc = NNN;
    break;

  case 0x3:
    if (chip->V[X] == NN)
      chip->pc += 2;
    break;

  case 0x4:
    if (chip->V[X] != NN)
      chip->pc += 2;
    break;

  case 0x5:
    if (N == 0 && chip->V[X] == chip->V[Y])
      chip->pc += 2;
    break;

  case 0x6:
    chip->V[X] = NN;
    break;

  case 0x7:
    chip->V[X] += NN;
    break;

  case 0x8:
    switch (N) {
    case 0:
      chip->V[X] = chip->V[Y];
      break;
    case 1:
      chip->V[X] |= chip->V[Y];
      break;
    case 2:
      chip->V[X] &= chip->V[Y];
      break;
    case 3:
      chip->V[X] ^= chip->V[Y];
      break;
    case 4:
      uint16_t sum = chip->V[X] + chip->V[Y];
      chip->V[0xF] = sum > 255;
      chip->V[X] = sum;
      break;
    case 5:
      chip->V[0xF] = chip->V[X] >= chip->V[Y];
      chip->V[X] -= chip->V[Y];
      break;
    case 6:
      chip->V[0xF] = (chip->V[X] & 1);
      chip->V[X] >>= 1;
      break;
    case 7:
      chip->V[0xF] = chip->V[Y] >= chip->V[X];
      chip->V[X] = chip->V[Y] - chip->V[X];
      break;
    case 0xE:
      chip->V[0xF] = (chip->V[X] & 0x80) >> 7;
      chip->V[X] <<= 1;
      break;
    }
    break;

  case 0x9:
    if (chip->V[X] != chip->V[Y] && N == 0)
      chip->pc += 2;
    break;

  case 0xA:
    chip->I = NNN;
    break;

  case 0xB:
    chip->pc = NNN + chip->V[0];
    break;

  case 0xC:
    chip->V[X] = random_byte() & NN;
    break;

  case 0xD:
    // printf("DRAW: PC: %04X I: %04X X=%d Y=%d N=%d\n", chip->pc - 2, chip->I,
    // chip->V[X], chip->V[Y], N);
    chip->V[0xF] = 0;
    for (int i = 0; i < N; i++) {
      uint8_t sprite = chip->memory[chip->I + i];
      for (int bit = 0; bit < 8; bit++) {

        int y = chip->V[Y] + i;
        int x = chip->V[X] + bit;

        if (x > 63)
          x %= 64;
        if (y > 31)
          y %= 32;
        uint8_t temp = chip->display[y][x];
        uint8_t pixel = (sprite >> (7 - bit)) & 1;

        if (pixel && temp)
          chip->V[0xF] = 1;
        chip->display[y][x] ^= pixel;
      }
    }
    /*for (int y = 0; y < 32; y++){
      for (int x = 0; x < 64; x++){
        if (chip->display[y][x] == 0){
          printf(".");
        }
        else{
          printf("&");
        }
      }
      printf("\n");
    }*/
    break;

  case 0xE:
    switch (NN) {
    case 0x9E:
      if (chip->keypad[chip->V[X]])
        chip->pc += 2;
      break;
    case 0xA1:
      if (!chip->keypad[chip->V[X]])
        chip->pc += 2;
      break;
    }
    break;

  case 0xF:
    switch (NN) {
    case 0x07:
      chip->V[X] = chip->delay_timer;
      break;
    case 0x15:
      chip->delay_timer = chip->V[X];
      break;
    case 0x18:
      chip->sound_timer = chip->V[X];
      break;
    case 0x1E:
      chip->I += chip->V[X];
      break;
    case 0x33:
      chip->memory[chip->I] = chip->V[X] / 100;
      chip->memory[chip->I + 1] = (chip->V[X] / 10) % 10;
      chip->memory[chip->I + 2] = chip->V[X] % 10;
      break;
    case 0x55:
      for (int i = 0; i <= X; i++) {
        chip->memory[chip->I + i] = chip->V[i];
      }
      break;
    case 0x65:
      for (int i = 0; i <= X; i++) {
        chip->V[i] = chip->memory[chip->I + i];
      }
      break;
    case 0x29:
      chip->I = FONT_START + chip->V[X] * 5;
      break;
    case 0x0A:
      if (chip->keypressed == true) {
        chip->V[X] = chip->last_key;
        chip->keypressed = false;
      } else {
        chip->pc -= 2;
      }
    }
    break;
  }
}
void emulate(Chip8 *chip, Timer *cpu_timer) {

  const double step = 1.0 / CLOCK_SPEED;
  uint64_t current = SDL_GetPerformanceCounter();
  // Similar to Timer implementation, I use difference between previous
  // timestamp and current timestamp
  double delta = (double)(current - cpu_timer->previous) / cpu_timer->frequency;
  cpu_timer->accumulator += delta;
  cpu_timer->previous = current;
  while (cpu_timer->accumulator >= step) {
    chip8_cycle(chip);
    cpu_timer->accumulator -= step;
  }
}
