#ifndef CHIP8_H
#define CHIP8_H

typedef struct {
    unsigned short opcode, I, pc;

    // 0x000 - 0x1ff
    // 0x050 - 0x0a0: font
    // 0x200 - 0xfff: rom & ram
    unsigned char memory[4096];

    unsigned char V[16];

    unsigned char gfx[64 * 32];

    unsigned char delay_timer;
    unsigned char sound_timer;

    unsigned short stack[16];
    unsigned char  sp;

    unsigned char key[16];

    unsigned char draw;

} CHIP8;

void chip8_init(CHIP8 *, const char *);
void chip8_exit(CHIP8 *);
void chip8_emulate(CHIP8 *);

#endif
