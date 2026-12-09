# CHIP-8 Emulator & Disassembler in C

A zero-dependency core CHIP-8 virtual machine emulator and binary disassembler written from scratch in C11, featuring hardware-accelerated rendering and input handling via SDL2.

## Features
- **Full Opcode Support:** Implements all 35 standard CHIP-8 opcodes (arithmetic, bitwise operations, subroutines, BCD conversion, timers, and XOR sprite rendering with collision detection).
- **SDL2 Graphics & Input:** 60 Hz main loop with 64x32 monochrome framebuffer scaled to a desktop window and mapped to a modern QWERTY keyboard.
- **Disassembler (disasm):** Translates raw .ch8 binary ROM machine code back into human-readable CHIP-8 assembly instructions.

## Build & Run

### Prerequisites (Ubuntu / WSL)
    sudo apt update && sudo apt install -y build-essential libsdl2-dev

### Compile
    make

### Usage
Run the emulator with a .ch8 ROM file:
    ./chip8 path/to/rom.ch8

Disassemble a ROM file into assembly instructions:
    ./disasm path/to/rom.ch8
