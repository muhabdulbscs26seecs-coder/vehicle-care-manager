#include "gui.h"

// GUI entry point.
// The final version must initialize/load the existing Database using the
// project's real storage API, then save/free it on exit. Do not guess those
// signatures: use include/storage.h and include/types.h.

int main()
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1280, 800, "Vehicle Care Manager");
    SetTargetFPS(60);

    GuiState state;
    initializeGui(state);

    while (!WindowShouldClose())
    {
        BeginDrawing();
        ClearBackground(RAYWHITE);
        drawGui(state);
        EndDrawing();
    }

    shutdownGui(state);
    CloseWindow();
    return 0;
}
