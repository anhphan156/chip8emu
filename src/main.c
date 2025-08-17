#include "chip8.h"
#include <raylib.h>

CHIP8 c8;

int main() {

    chip8_init(&c8);

    const int screen_width  = 640;
    const int screen_height = 320;

    InitWindow(screen_width, screen_height, "CHIP8 Emulator");
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(BLACK);
        DrawText("Hey there", 50, 50, 20, WHITE);
        EndDrawing();
    }

    CloseWindow();

    return 0;
}
