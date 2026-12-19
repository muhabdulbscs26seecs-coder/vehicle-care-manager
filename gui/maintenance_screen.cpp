#include "gui.h"

// Arham owns this file (coordinate with Abdullah, the maintenance-module owner).
// Display maintenance history and due/overdue alerts using include/maintenance.h.
// Add-service forms should call the existing maintenance logic.

void drawMaintenanceScreen(GuiContext& state)
{
    (void)state;
    DrawText("Maintenance", 260, 100, 28, DARKGRAY);
    DrawText("TODO: maintenance history, due status and add-service form",
             260, 150, 18, GRAY);
}
