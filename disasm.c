#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

void disassemble_opcode(uint16_t pc, uint16_t opcode) {
    uint8_t x = (opcode & 0x0F00) >> 8;
    uint8_t y = (opcode & 0x00F0) >> 4;
    uint8_t kk = opcode & 0x00FF;
    uint16_t nnn = opcode & 0x0FFF;
    uint8_t n = opcode & 0x000F;

    printf("0x%03X:  %04X   ->  ", pc, opcode);

    switch (opcode & 0xF000) {
        case 0x0000:
            if (opcode == 0x00E0) printf("CLS\n");
            else if (opcode == 0x00EE) printf("RET\n");
            else printf("SYS 0x%03X\n", nnn);
            break;
        case 0x1000: printf("JP 0x%03X\n", nnn); break;
        case 0x2000: printf("CALL 0x%03X\n", nnn); break;
        case 0x3000: printf("SE V%X, 0x%02X\n", x, kk); break;
        case 0x4000: printf("SNE V%X, 0x%02X\n", x, kk); break;
        case 0x5000: printf("SE V%X, V%X\n", x, y); break;
        case 0x6000: printf("LD V%X, 0x%02X\n", x, kk); break;
        case 0x7000: printf("ADD V%X, 0x%02X\n", x, kk); break;
        case 0x8000:
            switch (n) {
                case 0x0: printf("LD V%X, V%X\n", x, y); break;
                case 0x1: printf("OR V%X, V%X\n", x, y); break;
                case 0x2: printf("AND V%X, V%X\n", x, y); break;
                case 0x3: printf("XOR V%X, V%X\n", x, y); break;
                case 0x4: printf("ADD V%X, V%X\n", x, y); break;
                case 0x5: printf("SUB V%X, V%X\n", x, y); break;
                case 0x6: printf("SHR V%X\n", x); break;
                case 0x7: printf("SUBN V%X, V%X\n", x, y); break;
                case 0xE: printf("SHL V%X\n", x); break;
                default:  printf("DATA 0x%04X\n", opcode); break;
            }
            break;
        case 0x9000: printf("SNE V%X, V%X\n", x, y); break;
        case 0xA000: printf("LD I, 0x%03X\n", nnn); break;
        case 0xB000: printf("JP V0, 0x%03X\n", nnn); break;
        case 0xC000: printf("RND V%X, 0x%02X\n", x, kk); break;
        case 0xD000: printf("DRW V%X, V%X, %d\n", x, y, n); break;
        case 0xE000:
            if (kk == 0x9E) printf("SKP V%X\n", x);
            else if (kk == 0xA1) printf("SKNP V%X\n", x);
            else printf("DATA 0x%04X\n", opcode);
            break;
        case 0xF000:
            switch (kk) {
                case 0x07: printf("LD V%X, DT\n", x); break;
                case 0x0A: printf("LD V%X, K\n", x); break;
                case 0x15: printf("LD DT, V%X\n", x); break;
                case 0x18: printf("LD ST, V%X\n", x); break;
                case 0x1E: printf("ADD I, V%X\n", x); break;
                case 0x29: printf("LD F, V%X\n", x); break;
                case 0x33: printf("LD B, V%X\n", x); break;
                case 0x55: printf("LD [I], V%X\n", x); break;
                case 0x65: printf("LD V%X, [I]\n", x); break;
                default:   printf("DATA 0x%04X\n", opcode); break;
            }
            break;
    }
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Kullanim: %s <rom_dosyasi>\n", argv[0]);
        return 1;
    }

    FILE *f = fopen(argv[1], "rb");
    if (!f) {
        perror("Dosya acilamadi");
        return 1;
    }

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    rewind(f);

    uint8_t *buffer = malloc((size_t)size);
    fread(buffer, 1, (size_t)size, f);
    fclose(f);

    for (long i = 0; i + 1 < size; i += 2) {
        uint16_t opcode = (buffer[i] << 8) | buffer[i + 1];
        disassemble_opcode((uint16_t)(0x200 + i), opcode);
    }

    free(buffer);
    return 0;
}