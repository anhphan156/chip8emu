#include "chip8.h"
#include <fcntl.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

unsigned char chip8_fontset[80] = {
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

void           chip8_decode(CHIP8 *);
unsigned char *chip8_program_load(const char *, size_t *);

void chip8_init(CHIP8 *c8, const char *rom_name) {
    c8->pc     = 0x200;
    c8->opcode = 0;
    c8->I      = 0;
    c8->sp     = 0;
    c8->draw   = 0;

    // clear stack
    memset(c8->stack, 0, sizeof(c8->stack));

    // clear display
    memset(c8->gfx, 0, sizeof(c8->gfx));

    // clear registers
    memset(c8->V, 0, sizeof(c8->V));

    // clear memory
    memset(c8->memory, 0, sizeof(c8->memory));

    // load fontset
    for (int i = 0; i < 80; i++)
        c8->memory[i] = chip8_fontset[i];

    // load program
    size_t         buffer_size;
    unsigned char *source = chip8_program_load(rom_name, &buffer_size);
    if (buffer_size > 4096 - 512) {
        printf("Program is larger than memory");
    }
    for (int i = 0; i < buffer_size; i++)
        c8->memory[i + 512] = source[i];
    munmap(source, buffer_size);

    // clear timers
    c8->delay_timer = 0;
    c8->sound_timer = 0;
}

void chip8_emulate(CHIP8 *c8) {
    c8->opcode = c8->memory[c8->pc] << 8 | c8->memory[c8->pc + 1];

    // printf("PC = 0x%X -- OP = 0x%X\n", c8->pc, c8->opcode);
    chip8_decode(c8);

    if (c8->delay_timer > 0)
        c8->delay_timer -= 1;
}

void chip8_decode(CHIP8 *c8) {
    switch (c8->opcode & 0xF000) {
    case 0x0000: {
        switch (c8->opcode) {
        case 0x00E0:
            memset(c8->gfx, 0, sizeof(c8->gfx));
            c8->draw = 1;
            c8->pc += 2;
            break;

        case 0x00EE:
            c8->sp -= 1;
            c8->pc = c8->stack[c8->sp];
            break;

        default:
            c8->pc = c8->opcode & 0x0FFF;
            break;
        }

        break;
    }
    case 0x1000:
        c8->pc = c8->opcode & 0x0FFF;
        break;

    case 0x2000:
        c8->stack[c8->sp++] = c8->pc + 2;
        c8->pc              = c8->opcode & 0x0FFF;
        break;

    case 0x3000:
        if (c8->V[(c8->opcode & 0x0F00) >> 8] == (c8->opcode & 0x00FF)) {
            c8->pc += 4;
            break;
        }
        c8->pc += 2;
        break;

    case 0x4000:
        if (c8->V[(c8->opcode & 0x0F00) >> 8] != (c8->opcode & 0x00FF)) {
            c8->pc += 4;
            break;
        }
        c8->pc += 2;
        break;

    case 0x5000:
        if (c8->V[(c8->opcode & 0x0F00) >> 8] == c8->V[(c8->opcode & 0x00F0) >> 4]) {
            c8->pc += 4;
            break;
        }
        c8->pc += 2;
        break;

    case 0x6000:
        c8->V[(c8->opcode & 0x0F00) >> 8] = c8->opcode & 0x00FF;
        c8->pc += 2;
        break;

    case 0x7000:
        c8->V[(c8->opcode & 0x0F00) >> 8] += c8->opcode & 0x00FF;
        c8->pc += 2;
        break;

    case 0x8000: {
        unsigned char *VX = c8->V + ((c8->opcode & 0x0F00) >> 8);
        unsigned char *VY = c8->V + ((c8->opcode & 0x00F0) >> 4);
        switch (c8->opcode & 0x000F) {

        case 0x0000:
            *VX = *VY;
            c8->pc += 2;
            break;

        case 0x0001:
            *VX |= *VY;
            c8->pc += 2;
            break;

        case 0x0002:
            *VX &= *VY;
            c8->pc += 2;
            break;

        case 0x0003:
            *VX ^= *VY;
            c8->pc += 2;
            break;

        case 0x0004: {
            if (*VY > (0xFF - *VX)) {
                c8->V[0xF] = 1;
            } else {
                c8->V[0xF] = 0;
            }

            *VX += *VY;
            c8->pc += 2;
            break;
        }

        case 0x0005: {
            if (*VY > *VX) {
                c8->V[0xF] = 0;
            } else {
                c8->V[0xF] = 1;
            }

            *VX -= *VY;
            c8->pc += 2;
            break;
        }

        case 0x0006:
            c8->V[0xF] = *VX & 1;
            *VX >>= 1;
            c8->pc += 2;
            break;

        case 0x0007: {
            if (*VX > *VY) {
                c8->V[0xF] = 0;
            } else {
                c8->V[0xF] = 1;
            }

            *VX = *VY - *VX;
            c8->pc += 2;
            break;
        }

        case 0x000E:
            c8->V[0xF] = *VX >> 7;
            *VX <<= 1;
            c8->pc += 2;
            break;

        default:
            printf("Unknown opcode: 0x%X at 0x%X\n", c8->opcode, c8->pc);
            break;
        }

        break;
    }

    case 0x9000:
        if (c8->V[(c8->opcode & 0x0F00) >> 8] != c8->V[(c8->opcode & 0x00F0) >> 4]) {
            c8->pc += 4;
            break;
        }
        c8->pc += 2;
        break;

    case 0xA000:
        c8->I = c8->opcode & 0x0FFF;
        c8->pc += 2;
        break;

    case 0xB000:
        c8->pc = (c8->opcode & 0x0FFF) + c8->V[0];
        break;

    case 0xC000:
        c8->V[(c8->opcode & 0x0F00) >> 8] = (rand() & 0xFF) & (c8->opcode & 0x00FF);
        c8->pc += 2;
        break;

    case 0xD000: {
        unsigned char x      = c8->V[(c8->opcode & 0x0F00) >> 8];
        unsigned char y      = c8->V[(c8->opcode & 0x00F0) >> 4];
        unsigned char height = c8->opcode & 0x000F;
        unsigned char pixel;

        c8->V[0xF] = 0;
        for (int y_line = 0; y_line < height; y_line += 1) {
            pixel = c8->memory[c8->I + y_line];
            for (int x_line = 0; x_line < 8; x_line += 1) {
                if ((pixel & (0x80 >> x_line)) != 0) {
                    unsigned short coord = (y + y_line) * 64 + x + x_line;
                    if (c8->gfx[coord] == 1)
                        c8->V[0xF] = 1;

                    c8->gfx[coord] ^= 1;
                }
            }
        }
        c8->draw = 1;
        c8->pc += 2;
        break;
    }

    case 0xE000: {
        switch (c8->opcode & 0x00FF) {
        case 0x009E:
            if (c8->key[c8->V[(c8->opcode & 0x0F00) >> 8]] == 1) {
                c8->pc += 4;
                break;
            }
            c8->pc += 2;
            break;

        case 0x00A1:
            if (c8->key[c8->V[(c8->opcode & 0x0F00) >> 8]] == 0) {
                c8->pc += 4;
                break;
            }
            c8->pc += 2;
            break;

        default:
            printf("Unknown opcode: 0x%X at 0x%X\n", c8->opcode, c8->pc);
            break;
        }
        break;
    }

    case 0xF000: {
        unsigned char *VX = c8->V + ((c8->opcode & 0x0F00) >> 8);

        switch (c8->opcode & 0x00FF) {
        case 0x0007:
            *VX = c8->delay_timer;
            c8->pc += 2;
            break;

        case 0x000A: {
            int key_press = 0;
            for (int i = 0; i < 16; i += 1) {
                if (c8->key[i] != 0) {
                    *VX       = i;
                    key_press = 1;
                }
            }

            if (!key_press)
                return;

            c8->pc += 2;
            break;
        }

        case 0x0015:
            c8->delay_timer = *VX;
            c8->pc += 2;
            break;

        case 0x0018:
            c8->sound_timer = *VX;
            c8->pc += 2;
            break;

        case 0x001E:
            // if (c8->I + *VX > 0xFFF) {
            //     c8->V[0xF] = 1;
            // } else {
            //     c8->V[0xF] = 0;
            // }
            c8->I += *VX;
            c8->pc += 2;
            break;

        case 0x0029:
            c8->I = *VX * 0x5;
            c8->pc += 2;
            break;

        case 0x0033:
            c8->memory[c8->I + 0] = *VX / 100;
            c8->memory[c8->I + 1] = (*VX / 10) % 10;
            c8->memory[c8->I + 2] = (*VX % 100) % 10;
            c8->pc += 2;
            break;

        case 0x0055:
            for (int i = 0; i <= ((c8->opcode & 0x0F00) >> 8); i += 1) {
                c8->memory[c8->I + i] = c8->V[i];
            }
            c8->pc += 2;
            break;

        case 0x0065:
            for (int i = 0; i <= ((c8->opcode & 0x0F00) >> 8); i += 1) {
                c8->V[i] = c8->memory[c8->I + i];
            }
            c8->pc += 2;
            break;

        default:
            printf("Unknown opcode: 0x%X at 0x%X\n", c8->opcode, c8->pc);
            break;
        }
        break;
    }

    default:
        printf("Unknown opcode: 0x%X at 0x%X\n", c8->opcode, c8->pc);
        break;
    }
}

void chip8_exit(CHIP8 *c8) {
}

unsigned char *chip8_program_load(const char *rom_name, size_t *buffer_size) {
    struct stat    sb;
    unsigned char *buffer;

    int fd = open(rom_name, O_RDONLY);
    if (fd == -1) {
        perror("open");
        return NULL;
    }

    if (fstat(fd, &sb) == -1) {
        perror("fstat");
        return NULL;
    }

    buffer       = mmap(NULL, sb.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    *buffer_size = sb.st_size;

    close(fd);

    return buffer;
}
