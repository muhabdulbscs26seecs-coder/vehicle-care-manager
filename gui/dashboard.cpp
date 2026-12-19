#include "gui.h"

// Abdullah owns this file. Display summary cards and recent maintenance alerts.
// Read values from the existing Database and analytics/maintenance APIs.
// Do not calculate business totals independently in the GUI.

void drawDashboardScreen(GuiContext& state)
{
    (void)state;
    DrawText("Dashboard", 260, 100, 28, DARKGRAY);
    DrawText("TODO: vehicle summary, mileage snapshot, expense snapshot, alerts",
             260, 150, 18, GRAY);
}
