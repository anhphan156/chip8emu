#include "chip8.h"
#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef PLATFORM_WEB
#include <emscripten/emscripten.h>
#include <emscripten/html5.h>
#endif

#define FPS 240

CHIP8   c8;
Shader  shader;
Texture texture;

const int     screen_width  = 1280;
const int     screen_height = 640;
char          rom_name[512];
unsigned char switch_rom_interrupt = 0;

void update_frame();

int main() {
    srand((unsigned int)time(NULL));
    chip8_init(&c8, "programs/MAZE");

    InitWindow(screen_width, screen_height, "CHIP8 Emulator");
    SetTargetFPS(FPS);

    texture = LoadTextureFromImage((Image){.width = 64, .height = 32, .mipmaps = 1, .format = PIXELFORMAT_UNCOMPRESSED_GRAYSCALE});

#ifdef PLATFORM_WEB
    shader = LoadShader(NULL, "shaders_es/color.fs");

    // Make the canvas always full window
    double w, h;
    emscripten_get_element_css_size("#canvas", &w, &h);
    emscripten_set_canvas_element_size("#canvas", (int)w, (int)h);
    emscripten_set_main_loop(update_frame, FPS, 1);
#else
    shader = LoadShader(NULL, "shaders/color.fs");
    while (!WindowShouldClose()) {
        update_frame();
    }
#endif

    UnloadTexture(texture);
    UnloadShader(shader);

    CloseWindow();

    chip8_exit(&c8);

    return 0;
}

void update_frame() {
    c8.key[0]   = IsKeyDown(KEY_X);
    c8.key[1]   = IsKeyDown(KEY_ONE);
    c8.key[2]   = IsKeyDown(KEY_TWO);
    c8.key[3]   = IsKeyDown(KEY_THREE);
    c8.key[4]   = IsKeyDown(KEY_Q);
    c8.key[5]   = IsKeyDown(KEY_W);
    c8.key[6]   = IsKeyDown(KEY_E);
    c8.key[7]   = IsKeyDown(KEY_A);
    c8.key[8]   = IsKeyDown(KEY_S);
    c8.key[9]   = IsKeyDown(KEY_D);
    c8.key[0xA] = IsKeyDown(KEY_Z);
    c8.key[0xB] = IsKeyDown(KEY_C);
    c8.key[0xC] = IsKeyDown(KEY_FOUR);
    c8.key[0xD] = IsKeyDown(KEY_R);
    c8.key[0xE] = IsKeyDown(KEY_F);
    c8.key[0xF] = IsKeyDown(KEY_V);

    if (switch_rom_interrupt) {
        chip8_init(&c8, rom_name);
        switch_rom_interrupt = 0;
    }

    chip8_emulate(&c8);

    BeginDrawing();
    ClearBackground(BLACK);
    if (c8.draw) {
        UpdateTexture(texture, c8.gfx);
        c8.draw = 0;
    }
    BeginShaderMode(shader);
    DrawTexturePro(texture, (Rectangle){0, 0, texture.width, texture.height}, (Rectangle){0, 0, screen_width, screen_height}, (Vector2){0, 0}, 0, WHITE);
    EndShaderMode();
    EndDrawing();
}

#ifdef PLATFORM_WEB
EMSCRIPTEN_KEEPALIVE
void switch_rom(const char *new_rom_name) {
    strcpy(rom_name, new_rom_name);
    rom_name[sizeof(rom_name) - 1] = 0;
    switch_rom_interrupt           = 1;
}
#endif
