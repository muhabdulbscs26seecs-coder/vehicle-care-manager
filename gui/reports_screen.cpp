#include "gui.h"

// Arham owns this file. Provide an export action that calls the existing
// exportSummaryReport function from include/storage.h. Show the result/status
// returned by the storage layer. Do not write a second report implementation.

void drawReportsScreen(GuiContext& state)
{
    (void)state;
    DrawText("Reports", 260, 100, 28, DARKGRAY);
    DrawText("TODO: export summary report and show export status",
             260, 150, 18, GRAY);
}
