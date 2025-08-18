#include "chip8.h"
#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#ifdef PLATFORM_WEB
#include <emscripten/emscripten.h>
#include <emscripten/html5.h>
#endif

CHIP8   c8;
Shader  shader;
Texture texture;

const int screen_width  = 1280;
const int screen_height = 640;

void update_frame();

int main() {
    srand((unsigned int)time(NULL));
    chip8_init(&c8);

    InitWindow(screen_width, screen_height, "CHIP8 Emulator");
    SetTargetFPS(120);

    texture = LoadTextureFromImage((Image){.width = 64, .height = 32, .mipmaps = 1, .format = PIXELFORMAT_UNCOMPRESSED_GRAYSCALE});

#ifdef PLATFORM_WEB
    shader = LoadShader(NULL, "shaders_es/color.fs");

    // Make the canvas always full window
    double w, h;
    emscripten_get_element_css_size("#canvas", &w, &h);
    emscripten_set_canvas_element_size("#canvas", (int)w, (int)h);
    emscripten_set_main_loop(update_frame, 0, 1);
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
