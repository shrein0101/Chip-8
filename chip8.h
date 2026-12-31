#ifndef CHIP8_H
#define CHIP8_H
#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdint.h>
typedef struct {
  uint8_t memory[4096];
  uint8_t V[16]; // V0-VF registers
  uint16_t pc;   // program counter
  uint16_t I;    // index register

  uint16_t stack[16];
  uint8_t sp;

  uint8_t delay_timer;
  uint8_t sound_timer;

  uint8_t display[32][64];

  uint8_t keypad[16];
  uint16_t rom_end; // When does the ROM end?
  uint8_t last_key; // What is the last key which was pressed?
  bool keypressed;  // Is there a new keypress?

} Chip8;
typedef struct {
  uint64_t previous;  // Previous or initial timestamp of system clock
  uint64_t frequency; // At which rate the system clock changes
  double accumulator; // Accumulated time
} Timer;

void init_chip8(Chip8 *chip, Timer *cpu_timer);
void init_timer(Timer *time);
void load_mem(const char *file, Chip8 *chip);
void chip8_cycle(Chip8 *chip);
void emulate(Chip8 *chip, Timer *cpu_timer);
void Render(Timer *frequency, uint8_t display[][64], SDL_Texture *texture,
            SDL_Rect *rect, SDL_Renderer *renderer);
void Render_Frame(uint8_t display[][64], SDL_Texture *texture, SDL_Rect *rect,
                  SDL_Renderer *renderer);
void update_timers(Chip8 *chip, Timer *time);
uint8_t keypress(int in);
void input(Chip8 *chip, SDL_Event *event);
uint8_t random_byte();
#endif