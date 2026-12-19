#include "gui.h"

#include "storage.h"    // loadDatabase, saveDatabase
#include "vehicles.h"   // initDatabase, freeDatabase
#include "project_root.h"

// GUI entry point. Database lifecycle mirrors the console src/main.cpp:
//   initDatabase -> loadDatabase -> (run) -> saveDatabase -> freeDatabase
// It happens here, once. Screens only use GuiContext::db.

int main()
{
    setProjectWorkingDirectory();
    Database db;
    initDatabase(db);

    int skippedLines = 0;
    const bool loadedOk = loadDatabase(db, DATA_FOLDER, skippedLines);
    if (!loadedOk)
    {
        TraceLog(LOG_ERROR, "Could not read the data files in '%s'. "
                            "Existing data will NOT be overwritten on exit.", DATA_FOLDER);
    }
    if (skippedLines > 0)
    {
        TraceLog(LOG_WARNING, "%d damaged line(s) in the data files were skipped.", skippedLines);
    }

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1280, 800, "Vehicle Care Manager");
    SetTargetFPS(60);

    {
        // GuiContext lives in its own scope so that it (and every screen's private
        // state) is destroyed before CloseWindow().
        GuiContext state(db);
        state.databaseLoadedOk = loadedOk;
        state.skippedLines = skippedLines;
        initializeGui(state);

        while (!WindowShouldClose())
        {
            BeginDrawing();
            ClearBackground(RAYWHITE);
            drawGui(state);
            EndDrawing();
        }

        shutdownGui(state);
    }
    CloseWindow();

    // Save once on exit, like the console. If loading failed we do not save: that
    // would replace data we could not read with an empty database.
    int exitCode = 0;
    if (loadedOk)
    {
        if (!saveDatabase(db, DATA_FOLDER))
        {
            TraceLog(LOG_ERROR, "Saving the data files to '%s' FAILED. Changes were not saved.",
                     DATA_FOLDER);
            exitCode = 1;
        }
    }
    else
    {
        exitCode = 1;
    }

    freeDatabase(db);
    return exitCode;
}
