#include "gui.h"
#include "raygui.h"

// Sets one raygui colour. Colours are 0xRRGGBBAA; raygui stores them as int.
static void setStyleColor(int property, unsigned int rgba)
{
    GuiSetStyle(DEFAULT, property, static_cast<int>(rgba));
}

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

    // ----- UI font and colours -----
    // Loaded once here, after InitWindow(), and unloaded in shutdownGui(). The paths are
    // relative to the project root, like data/. Loaded at 48 px and drawn smaller, so text stays sharp.
    state.uiFont = LoadFontEx("gui/assets/fonts/Inter-Regular.otf", 48, nullptr, 0);
    state.uiFontBold = LoadFontEx("gui/assets/fonts/Inter-SemiBold.otf", 48, nullptr, 0);
    if (IsFontValid(state.uiFont))
    {
        SetTextureFilter(state.uiFont.texture, TEXTURE_FILTER_BILINEAR);
        GuiSetFont(state.uiFont);
    }
    if (IsFontValid(state.uiFontBold))
    {
        SetTextureFilter(state.uiFontBold.texture, TEXTURE_FILTER_BILINEAR);
    }

    GuiSetStyle(DEFAULT, TEXT_SIZE, 18);
    setStyleColor(BORDER_COLOR_NORMAL,  0xB8C2CFFFu);   // slate border
    setStyleColor(BASE_COLOR_NORMAL,    0xF4F6F9FFu);   // off-white control
    setStyleColor(TEXT_COLOR_NORMAL,    0x2B3A4FFFu);   // dark slate text
    setStyleColor(BORDER_COLOR_FOCUSED, 0x2F6FB0FFu);   // blue when hovered
    setStyleColor(BASE_COLOR_FOCUSED,   0xE3ECF7FFu);
    setStyleColor(TEXT_COLOR_FOCUSED,   0x1D4E89FFu);
    setStyleColor(BORDER_COLOR_PRESSED, 0x1D4E89FFu);   // blue when pressed or selected
    setStyleColor(BASE_COLOR_PRESSED,   0x2F6FB0FFu);
    setStyleColor(TEXT_COLOR_PRESSED,   0xFFFFFFFFu);
    setStyleColor(BORDER_COLOR_DISABLED, 0xD0D6DEFFu);
    setStyleColor(BASE_COLOR_DISABLED,   0xE6EAEFFFu);
    setStyleColor(TEXT_COLOR_DISABLED,   0x9AA5B1FFu);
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

    drawUiText(state, "VEHICLE CARE", 22, 24, 20, WHITE);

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

    drawUiText(state, "Vehicle Care Manager", static_cast<int>(sidebarWidth + 28),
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
    // Unload the UI fonts while the window is still open. Raygui goes back to its own default font.
    if (IsFontValid(state.uiFont))
    {
        UnloadFont(state.uiFont);
    }
    if (IsFontValid(state.uiFontBold))
    {
        UnloadFont(state.uiFontBold);
    }
    state.uiFont = Font{};
    state.uiFontBold = Font{};
    GuiSetFont(GetFontDefault());

    // Destroy every screen's private state now, while the window (and OpenGL
    // context) still exists, in case a screen owns a texture or font.
    state.dashboardData.reset();
    state.vehicleData.reset();
    state.fuelData.reset();
    state.maintenanceData.reset();
    state.analyticsData.reset();
    state.reportsData.reset();
}

// Draws text with the UI font. Size 22 and up uses the bold weight.
// If the font files could not be loaded, it falls back to raylib's built-in font.
void drawUiText(const GuiContext& state, const char* text, float x, float y, float size, Color color)
{
    const Font& font = (size >= 22.0f) ? state.uiFontBold : state.uiFont;
    if (!IsFontValid(font))
    {
        DrawText(text, static_cast<int>(x), static_cast<int>(y), static_cast<int>(size), color);
        return;
    }
    DrawTextEx(font, text, Vector2{ x, y }, size, 0.0f, color);
}
