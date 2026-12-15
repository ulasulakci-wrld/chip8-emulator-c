#include <SDL2/SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MEMORY_SIZE 4096
#define GFX_WIDTH 64
#define GFX_HEIGHT 32
#define SCALE 15
#define START_ADDRESS 0x200
#define FONTSET_START 0x050
#define SAMPLE_RATE 44100
#define TONE_FREQ 440

typedef struct {
    uint8_t memory[MEMORY_SIZE];
    uint8_t V[16];
    uint16_t I;
    uint16_t pc;
    uint16_t stack[16];
    uint8_t sp;
    uint8_t delay_timer;
    uint8_t sound_timer;
    uint8_t gfx[GFX_WIDTH * GFX_HEIGHT];
    uint8_t keypad[16];
} Chip8;

const uint8_t fontset[80] = {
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

// sound_timer > 0 iken gerçek zamanlı 440 Hz kare dalga (square wave) üretir
void audio_callback(void *userdata, Uint8 *stream, int len) {
    Chip8 *cpu = (Chip8 *)userdata;
    int16_t *samples = (int16_t *)stream;
    int sample_count = len / (int)sizeof(int16_t);
    static uint32_t sample_index = 0;
    const uint32_t half_period = SAMPLE_RATE / (TONE_FREQ * 2);

    for (int i = 0; i < sample_count; i++) {
        if (cpu->sound_timer > 0) {
            samples[i] = ((sample_index / half_period) % 2) ? 3000 : -3000;
        } else {
            samples[i] = 0;
        }
        sample_index++;
    }
}

void chip8_init(Chip8 *cpu) {
    memset(cpu, 0, sizeof(Chip8));
    cpu->pc = START_ADDRESS;
    memcpy(&cpu->memory[FONTSET_START], fontset, sizeof(fontset));
    srand((unsigned int)time(NULL));
}

int chip8_load_rom(Chip8 *cpu, const char *filename) {
    FILE *file = fopen(filename, "rb");
    if (!file) {
        perror("ROM dosyasi acilamadi");
        return 0;
    }
    fseek(file, 0, SEEK_END);
    long rom_size = ftell(file);
    rewind(file);

    if (rom_size > (MEMORY_SIZE - START_ADDRESS)) {
        fprintf(stderr, "Hata: ROM dosyasi bellege sigmiyor.\n");
        fclose(file);
        return 0;
    }

    size_t bytes_read = fread(&cpu->memory[START_ADDRESS], 1, (size_t)rom_size, file);
    fclose(file);
    return bytes_read == (size_t)rom_size;
}

void chip8_cycle(Chip8 *cpu) {
    uint16_t opcode = (cpu->memory[cpu->pc] << 8) | cpu->memory[cpu->pc + 1];
    cpu->pc += 2;

    uint8_t x = (opcode & 0x0F00) >> 8;
    uint8_t y = (opcode & 0x00F0) >> 4;
    uint8_t kk = opcode & 0x00FF;
    uint16_t nnn = opcode & 0x0FFF;
    uint8_t n = opcode & 0x000F;

    switch (opcode & 0xF000) {
        case 0x0000:
            if (opcode == 0x00E0) memset(cpu->gfx, 0, sizeof(cpu->gfx));
            else if (opcode == 0x00EE) {
                cpu->sp--;
                cpu->pc = cpu->stack[cpu->sp];
            }
            break;
        case 0x1000: cpu->pc = nnn; break;
        case 0x2000:
            cpu->stack[cpu->sp] = cpu->pc;
            cpu->sp++;
            cpu->pc = nnn;
            break;
        case 0x3000: if (cpu->V[x] == kk) cpu->pc += 2; break;
        case 0x4000: if (cpu->V[x] != kk) cpu->pc += 2; break;
        case 0x5000: if (cpu->V[x] == cpu->V[y]) cpu->pc += 2; break;
        case 0x6000: cpu->V[x] = kk; break;
        case 0x7000: cpu->V[x] += kk; break;
        case 0x8000:
            switch (n) {
                case 0x0: cpu->V[x] = cpu->V[y]; break;
                case 0x1: cpu->V[x] |= cpu->V[y]; break;
                case 0x2: cpu->V[x] &= cpu->V[y]; break;
                case 0x3: cpu->V[x] ^= cpu->V[y]; break;
                case 0x4: {
                    uint16_t sum = cpu->V[x] + cpu->V[y];
                    cpu->V[0xF] = (sum > 0xFF) ? 1 : 0;
                    cpu->V[x] = sum & 0xFF;
                    break;
                }
                case 0x5: {
                    uint8_t flag = (cpu->V[x] >= cpu->V[y]) ? 1 : 0;
                    cpu->V[x] -= cpu->V[y];
                    cpu->V[0xF] = flag;
                    break;
                }
                case 0x6: {
                    uint8_t flag = cpu->V[x] & 0x1;
                    cpu->V[x] >>= 1;
                    cpu->V[0xF] = flag;
                    break;
                }
                case 0x7: {
                    uint8_t flag = (cpu->V[y] >= cpu->V[x]) ? 1 : 0;
                    cpu->V[x] = cpu->V[y] - cpu->V[x];
                    cpu->V[0xF] = flag;
                    break;
                }
                case 0xE: {
                    uint8_t flag = (cpu->V[x] & 0x80) >> 7;
                    cpu->V[x] <<= 1;
                    cpu->V[0xF] = flag;
                    break;
                }
            }
            break;
        case 0x9000: if (cpu->V[x] != cpu->V[y]) cpu->pc += 2; break;
        case 0xA000: cpu->I = nnn; break;
        case 0xB000: cpu->pc = nnn + cpu->V[0]; break;
        case 0xC000: cpu->V[x] = (rand() % 256) & kk; break;
        case 0xD000: {
            uint8_t start_x = cpu->V[x] % GFX_WIDTH;
            uint8_t start_y = cpu->V[y] % GFX_HEIGHT;
            cpu->V[0xF] = 0;
            for (uint8_t row = 0; row < n; row++) {
                uint8_t sprite_byte = cpu->memory[cpu->I + row];
                for (uint8_t col = 0; col < 8; col++) {
                    if ((sprite_byte & (0x80 >> col)) != 0) {
                        uint8_t px = (start_x + col) % GFX_WIDTH;
                        uint8_t py = (start_y + row) % GFX_HEIGHT;
                        uint16_t idx = py * GFX_WIDTH + px;
                        if (cpu->gfx[idx] == 1) cpu->V[0xF] = 1;
                        cpu->gfx[idx] ^= 1;
                    }
                }
            }
            break;
        }
        case 0xE000:
            if (kk == 0x9E && cpu->keypad[cpu->V[x] & 0xF]) cpu->pc += 2;
            else if (kk == 0xA1 && !cpu->keypad[cpu->V[x] & 0xF]) cpu->pc += 2;
            break;
        case 0xF000:
            switch (kk) {
                case 0x07: cpu->V[x] = cpu->delay_timer; break;
                case 0x0A: {
                    int pressed = 0;
                    for (uint8_t i = 0; i < 16; i++) {
                        if (cpu->keypad[i]) {
                            cpu->V[x] = i;
                            pressed = 1;
                            break;
                        }
                    }
                    if (!pressed) cpu->pc -= 2;
                    break;
                }
                case 0x15: cpu->delay_timer = cpu->V[x]; break;
                case 0x18: cpu->sound_timer = cpu->V[x]; break;
                case 0x1E: cpu->I += cpu->V[x]; break;
                case 0x29: cpu->I = FONTSET_START + ((cpu->V[x] & 0xF) * 5); break;
                case 0x33:
                    cpu->memory[cpu->I]     = cpu->V[x] / 100;
                    cpu->memory[cpu->I + 1] = (cpu->V[x] / 10) % 10;
                    cpu->memory[cpu->I + 2] = cpu->V[x] % 10;
                    break;
                case 0x55:
                    for (uint8_t i = 0; i <= x; i++) cpu->memory[cpu->I + i] = cpu->V[i];
                    break;
                case 0x65:
                    for (uint8_t i = 0; i <= x; i++) cpu->V[i] = cpu->memory[cpu->I + i];
                    break;
            }
            break;
    }
}

void handle_input(Chip8 *cpu, SDL_Event *event, int *running) {
    if (event->type == SDL_QUIT) {
        *running = 0;
    } else if (event->type == SDL_KEYDOWN || event->type == SDL_KEYUP) {
        uint8_t state = (event->type == SDL_KEYDOWN) ? 1 : 0;
        switch (event->key.keysym.sym) {
            case SDLK_ESCAPE: if (state) *running = 0; break;
            case SDLK_1: cpu->keypad[0x1] = state; break;
            case SDLK_2: cpu->keypad[0x2] = state; break;
            case SDLK_3: cpu->keypad[0x3] = state; break;
            case SDLK_4: cpu->keypad[0xC] = state; break;
            case SDLK_q: cpu->keypad[0x4] = state; break;
            case SDLK_w: cpu->keypad[0x5] = state; break;
            case SDLK_e: cpu->keypad[0x6] = state; break;
            case SDLK_r: cpu->keypad[0xD] = state; break;
            case SDLK_a: cpu->keypad[0x7] = state; break;
            case SDLK_s: cpu->keypad[0x8] = state; break;
            case SDLK_d: cpu->keypad[0x9] = state; break;
            case SDLK_f: cpu->keypad[0xE] = state; break;
            case SDLK_z: cpu->keypad[0xA] = state; break;
            case SDLK_x: cpu->keypad[0x0] = state; break;
            case SDLK_c: cpu->keypad[0xB] = state; break;
            case SDLK_v: cpu->keypad[0xF] = state; break;
        }
    }
}

int main(int argc, char **argv) {
    Chip8 cpu;
    chip8_init(&cpu);

    if (argc >= 2) {
        if (!chip8_load_rom(&cpu, argv[1])) return 1;
    } else {
        // Space tuşuna basıldığında 440 Hz bip sesi veren interaktif demo
        uint8_t interactive_demo[] = {
            0x60, 0x1E, // V0 = 30
            0x61, 0x0E, // V1 = 14
            0x62, 0x0A, // V2 = 'A'
            0xF2, 0x29, // I = 'A' font adresi
            // Döngü (0x208):
            0x00, 0xE0, // CLS
            0xD0, 0x15, // DRW V0, V1, 5
            0x63, 0x05, // V3 = 5 ('W' -> Yukarı & Bip)
            0xE3, 0xA1, // SKNP V3
            0x71, 0xFF, // V1 -= 1
            0xE3, 0xA1, // SKNP V3
            0x64, 0x04, // V4 = 4
            0xE3, 0xA1, // SKNP V3
            0xF4, 0x18, // LD ST, V4 (Bip sesi çal)
            0x63, 0x08, // V3 = 8 ('S' -> Aşağı)
            0xE3, 0xA1, // SKNP V3
            0x71, 0x01, // V1 += 1
            0x63, 0x07, // V3 = 7 ('A' -> Sol)
            0xE3, 0xA1, // SKNP V3
            0x70, 0xFF, // V0 -= 1
            0x63, 0x09, // V3 = 9 ('D' -> Sağ)
            0xE3, 0xA1, // SKNP V3
            0x70, 0x01, // V0 += 1
            0x12, 0x08  // JP 0x208
        };
        memcpy(&cpu.memory[START_ADDRESS], interactive_demo, sizeof(interactive_demo));
    }

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
        fprintf(stderr, "SDL baslatilamadi: %s\n", SDL_GetError());
        return 1;
    }

    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = SAMPLE_RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 512;
    want.callback = audio_callback;
    want.userdata = &cpu;

    SDL_AudioDeviceID audio_dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (audio_dev > 0) {
        SDL_PauseAudioDevice(audio_dev, 0);
    }

    SDL_Window *window = SDL_CreateWindow(
        "CHIP-8 Emulator (C + SDL2 Audio/Video)",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        GFX_WIDTH * SCALE, GFX_HEIGHT * SCALE,
        SDL_WINDOW_SHOWN
    );
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    int running = 1;
    SDL_Event event;

    while (running) {
        while (SDL_PollEvent(&event)) {
            handle_input(&cpu, &event, &running);
        }

        for (int i = 0; i < 10; i++) {
            chip8_cycle(&cpu);
        }

        if (cpu.delay_timer > 0) cpu.delay_timer--;
        if (cpu.sound_timer > 0) cpu.sound_timer--;

        SDL_SetRenderDrawColor(renderer, 15, 25, 20, 255);
        SDL_RenderClear(renderer);

        SDL_SetRenderDrawColor(renderer, 50, 255, 130, 255);
        for (int y = 0; y < GFX_HEIGHT; y++) {
            for (int x = 0; x < GFX_WIDTH; x++) {
                if (cpu.gfx[y * GFX_WIDTH + x]) {
                    SDL_Rect pixel = { x * SCALE, y * SCALE, SCALE - 1, SCALE - 1 };
                    SDL_RenderFillRect(renderer, &pixel);
                }
            }
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    if (audio_dev > 0) SDL_CloseAudioDevice(audio_dev);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
