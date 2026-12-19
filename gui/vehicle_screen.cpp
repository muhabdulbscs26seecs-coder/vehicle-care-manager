#include "gui.h"

// Aliyan owns this file. Implement vehicle list, selection, add, edit and remove
// forms. Call the existing functions declared in include/vehicles.h.
// Confirm destructive actions and display returned success/failure in the GUI.

void drawVehicleScreen(GuiContext& state)
{
    (void)state;
    DrawText("Vehicles", 260, 100, 28, DARKGRAY);
    DrawText("TODO: vehicle list and add/edit/remove forms", 260, 150, 18, GRAY);
}
