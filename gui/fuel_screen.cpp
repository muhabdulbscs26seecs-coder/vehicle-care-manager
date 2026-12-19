#include "gui.h"

// Aliyan owns this file. Implement fuel-log entry and mileage/cost summaries.
// Call existing functions declared in include/fuel.h. Validate form fields before
// calling business logic; do not duplicate mileage calculations here.

void drawFuelScreen(GuiContext& state)
{
    (void)state;
    DrawText("Fuel & Mileage", 260, 100, 28, DARKGRAY);
    DrawText("TODO: refuelling form, fuel history and mileage summary",
             260, 150, 18, GRAY);
}
