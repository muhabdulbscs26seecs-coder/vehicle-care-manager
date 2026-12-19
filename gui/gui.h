#pragma once

#include <memory>

#include "raylib.h"
#include "types.h"   // Database, Vehicle, Alert, ... (the project's shared contract)

// GUI architecture for Vehicle Care Manager.
// RULES:
// 1. Keep business logic in the existing src/ and include/ modules (vcm_core).
// 2. GUI files draw controls, collect user input, and call that existing logic.
// 3. Do not duplicate vehicle, fuel, maintenance, analytics, or storage algorithms.
// 4. The Database is owned by main() in gui_main.cpp. Screens use it through
//    GuiContext::db and must NEVER call initDatabase, loadDatabase or freeDatabase.
//    gui_main.cpp loads once at start-up and saves + frees once at exit, exactly
//    like the console main.cpp.
// 5. No global variables. Screen-private state lives in GuiContext (see ScreenData).

enum class GuiScreen
{
    Dashboard,
    Vehicles,
    Fuel,
    Maintenance,
    Analytics,
    Reports
};

// Type-erased storage for ONE screen's private state (form text, scroll position,
// edit mode, status message, ...). It lets every screen keep its own data without
// editing this header, so the screen files stay independent. See screenData() below.
using ScreenData = std::shared_ptr<void>;

// Shared GUI state, created once in gui_main.cpp and passed by reference to every
// screen. It is never copied (the Database it refers to is not copyable).
// (Named GuiContext, not GuiState: raygui.h already defines an enum GuiState.)
struct GuiContext
{
    explicit GuiContext(Database& database) : db(database) {}
    GuiContext(const GuiContext&) = delete;
    GuiContext& operator=(const GuiContext&) = delete;

    // ----- application data (owned by main(), not by the GUI) -----
    Database& db;                       // pass to the M2-M6 functions: addVehicle(state.db, v)

    // Result of the start-up loadDatabase() call, kept so the Dashboard can tell the user.
    bool databaseLoadedOk = true;       // false: a data file existed but could not be read
    int  skippedLines     = 0;          // damaged lines skipped while loading (same as console)

    // ----- navigation / shared selection -----
    GuiScreen currentScreen = GuiScreen::Dashboard;
    int  selectedVehicleId  = -1;       // a Vehicle::id, or -1 for none; resolve with
                                        // findVehicleIndexById(state.db, id) before use
    bool showExitConfirmation = false;

    // ----- one private slot per screen (each screen file uses only its own) -----
    ScreenData dashboardData;
    ScreenData vehicleData;
    ScreenData fuelData;
    ScreenData maintenanceData;
    ScreenData analyticsData;
    ScreenData reportsData;

    // ----- UI font (loaded in initializeGui, unloaded in shutdownGui) -----
    Font uiFont{};          // regular text: Inter Regular
    Font uiFontBold{};      // headings: Inter SemiBold (used for text of size 22 and up)
};

// Returns the screen's private state of type T, creating it on first use.
// Usage inside e.g. vehicle_screen.cpp (T is declared in that .cpp file only):
//
//     namespace { struct VehicleScreenData { char nameBuffer[64] = ""; bool editing = false; }; }
//     void drawVehicleScreen(GuiContext& state) {
//         VehicleScreenData& screen = screenData<VehicleScreenData>(state.vehicleData);
//         ...
//     }
//
// Always use the same T for the same slot. Do not store pointers into state.db arrays
// across frames: addVehicle/growVehicles/removeVehicle can move or shift the records.
template <typename T>
T& screenData(ScreenData& slot)
{
    if (!slot)
    {
        slot = std::make_shared<T>();
    }
    return *static_cast<T*>(slot.get());
}

// Initializes GUI-wide state/resources after InitWindow().
void initializeGui(GuiContext& state);

// Draws the shared navigation/sidebar and dispatches the active screen.
void drawGui(GuiContext& state);

// Releases GUI-owned resources (including every screen's private state) while the
// window is still open, i.e. before CloseWindow().
void shutdownGui(GuiContext& state);

// Draws text with the UI font (Inter). Size 22 and up uses the bold weight, so headings stand out.
// If the font files could not be loaded, it falls back to raylib's built-in font.
void drawUiText(const GuiContext& state, const char* text, float x, float y, float size, Color color);

// Screen functions. Keep each screen in its own .cpp file to avoid merge conflicts.
void drawDashboardScreen(GuiContext& state);
void drawVehicleScreen(GuiContext& state);
void drawFuelScreen(GuiContext& state);
void drawMaintenanceScreen(GuiContext& state);
void drawAnalyticsScreen(GuiContext& state);
void drawReportsScreen(GuiContext& state);
