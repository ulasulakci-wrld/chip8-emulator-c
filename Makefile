CC = gcc
CFLAGS = -Wall -Wextra -std=c11
SDL_FLAGS = $(shell sdl2-config --cflags --libs)

all: chip8 disasm

chip8: chip8.c
	$(CC) $(CFLAGS) chip8.c -o chip8 $(SDL_FLAGS)

disasm: disasm.c
	$(CC) $(CFLAGS) disasm.c -o disasm

clean:
	rm -f chip8 disasm
