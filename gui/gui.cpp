#include "gui.h"
#include "raygui.h"

// Shared GUI shell: navigation and screen dispatch.
// Keep this file owned by the integration lead (Abdullah). Teammates should
// implement only their assigned screen files unless a shared change is agreed.

void initializeGui(GuiContext& state)
{
    // Only navigation state is reset here. state.db, databaseLoadedOk and
    // skippedLines were set by gui_main.cpp and must be left alone.
    state.currentScreen = GuiScreen::Dashboard;
    state.selectedVehicleId = -1;
    state.showExitConfirmation = false;

    // TODO: configure Raygui style/theme here after the team agrees on colours.
}

void drawGui(GuiContext& state)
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

    GuiListView(navArea, navItems, nullptr, &active);

    // Raygui reports the selection ONLY through 'active' (its return value is
    // always 0), and clicking the already-selected row sets it to -1. Accept
    // only a valid screen index so the current screen can never become invalid.
    if (active >= 0 && active <= static_cast<int>(GuiScreen::Reports))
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

void shutdownGui(GuiContext& state)
{
    // TODO: unload any fonts/textures owned by the GUI shell here.

    // Destroy every screen's private state now, while the window (and OpenGL
    // context) still exists, in case a screen owns a texture or font.
    state.dashboardData.reset();
    state.vehicleData.reset();
    state.fuelData.reset();
    state.maintenanceData.reset();
    state.analyticsData.reset();
    state.reportsData.reset();
}
