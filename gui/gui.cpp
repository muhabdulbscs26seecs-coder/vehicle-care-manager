#include "gui.h"
#include "raygui.h"

// Shared GUI shell: navigation and screen dispatch.
// Keep this file owned by the integration lead (Abdullah). Teammates should
// implement only their assigned screen files unless a shared change is agreed.

void initializeGui(GuiState& state)
{
    state.currentScreen = GuiScreen::Dashboard;
    state.selectedVehicleId = -1;
    state.showExitConfirmation = false;

    // TODO: configure Raygui style/theme here after the team agrees on colours.
}

void drawGui(GuiState& state)
{
    const float sidebarWidth = 220.0f;
    const float topBarHeight = 64.0f;
    const float screenWidth = static_cast<float>(GetScreenWidth());
    const float screenHeight = static_cast<float>(GetScreenHeight());

    DrawRectangle(0, 0, static_cast<int>(screenWidth),
                  static_cast<int>(screenHeight), Color{245, 247, 250, 255});
    DrawRectangle(0, 0, static_cast<int>(sidebarWidth),
                  static_cast<int>(screenHeight), Color{29, 41, 57, 255});
    DrawRectangle(static_cast<int>(sidebarWidth), 0,
                  static_cast<int>(screenWidth - sidebarWidth),
                  static_cast<int>(topBarHeight), WHITE);

    DrawText("VEHICLE CARE", 22, 24, 20, WHITE);

    Rectangle navArea{12, 100, sidebarWidth - 24, 330};
    const char* navItems = "Dashboard;Vehicles;Fuel;Maintenance;Analytics;Reports";
    int active = static_cast<int>(state.currentScreen);

    if (GuiListView(navArea, navItems, nullptr, &active))
    {
        state.currentScreen = static_cast<GuiScreen>(active);
    }

    DrawText("Vehicle Care Manager", static_cast<int>(sidebarWidth + 28),
             20, 22, Color{35, 45, 60, 255});

    switch (state.currentScreen)
    {
        case GuiScreen::Dashboard:
            drawDashboardScreen(state);
            break;
        case GuiScreen::Vehicles:
            drawVehicleScreen(state);
            break;
        case GuiScreen::Fuel:
            drawFuelScreen(state);
            break;
        case GuiScreen::Maintenance:
            drawMaintenanceScreen(state);
            break;
        case GuiScreen::Analytics:
            drawAnalyticsScreen(state);
            break;
        case GuiScreen::Reports:
            drawReportsScreen(state);
            break;
    }
}

void shutdownGui(GuiState& state)
{
    // TODO: unload any fonts/textures owned by the GUI here.
    (void)state;
}
