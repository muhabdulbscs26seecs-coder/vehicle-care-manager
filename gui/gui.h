#pragma once

#include "raylib.h"

// GUI architecture scaffold for Vehicle Care Manager.
// IMPORTANT:
// 1. Keep business logic in the existing src/ and include/ modules.
// 2. GUI files draw controls, collect user input, and call existing logic.
// 3. Do not duplicate vehicle, fuel, maintenance, analytics, or storage algorithms.
// 4. The exact Database and function signatures must be aligned with the existing
//    project headers by the integration lead before implementation.

enum class GuiScreen
{
    Dashboard,
    Vehicles,
    Fuel,
    Maintenance,
    Analytics,
    Reports
};

// Shared GUI state. Add the project's Database reference/pointer only after
// checking include/types.h and the existing database lifecycle.
struct GuiState
{
    GuiScreen currentScreen = GuiScreen::Dashboard;
    int selectedVehicleId = -1;
    bool showExitConfirmation = false;
};

// Initializes GUI-wide state/resources after InitWindow().
void initializeGui(GuiState& state);

// Draws the shared navigation/sidebar and dispatches the active screen.
void drawGui(GuiState& state);

// Releases GUI-owned resources before CloseWindow().
void shutdownGui(GuiState& state);

// Screen functions. Keep each screen in its own .cpp file to avoid merge conflicts.
void drawDashboardScreen(GuiState& state);
void drawVehicleScreen(GuiState& state);
void drawFuelScreen(GuiState& state);
void drawMaintenanceScreen(GuiState& state);
void drawAnalyticsScreen(GuiState& state);
void drawReportsScreen(GuiState& state);
