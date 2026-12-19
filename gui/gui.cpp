#include <string>

#include "gui.h"
#include "logo.h"
#include "raygui.h"
#include "datetime_utils.h"   // getTodayDate, dateToString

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
    if (!IsFontValid(state.uiFont) || !IsFontValid(state.uiFontBold))
    {
        // Without this message a wrong working folder silently gives the default font.
        TraceLog(LOG_WARNING, "UI fonts not found in gui/assets/fonts/. Start the program from the project folder.");
    }

    setLogoWindowIcon();    // window and taskbar icon (same mark as the sidebar logo)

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

// ----- shell drawing helpers (file-private) -----

namespace {

const float SIDEBAR_WIDTH = 220.0f;
const float TOP_BAR_HEIGHT = 64.0f;

const Color PAGE_TOP        = Color{ 214, 228, 246, 255 };   // soft blue under the top bar
const Color PAGE_BOTTOM     = Color{ 238, 244, 251, 255 };   // fades to a light tint at the bottom
const Color PAGE_RING       = Color{ 47, 111, 176, 255 };    // faint gauge rings (drawn with low alpha)
const Color TOP_BAR_RIGHT   = Color{ 233, 241, 252, 255 };
const Color BRAND_BLUE      = Color{ 47, 111, 176, 255 };
const Color BRAND_TEAL      = Color{ 56, 189, 172, 255 };
const Color SIDEBAR_TOP     = Color{ 33, 47, 68, 255 };
const Color SIDEBAR_BOTTOM  = Color{ 18, 26, 38, 255 };
const Color SIDEBAR_TEXT    = Color{ 203, 213, 225, 255 };
const Color SIDEBAR_MUTED   = Color{ 120, 135, 155, 255 };
const Color SIDEBAR_ACCENT  = Color{ 143, 180, 222, 255 };
const Color SIDEBAR_LINE    = Color{ 255, 255, 255, 25 };
const Color TOP_BAR_LINE    = Color{ 226, 231, 238, 255 };
const Color TOP_BAR_TEXT    = Color{ 35, 45, 60, 255 };
const Color TOP_BAR_MUTED   = Color{ 110, 125, 145, 255 };

// One entry per GuiScreen, in the same order as the enum.
const int SCREEN_COUNT = 6;
const char* const SCREEN_NAMES[SCREEN_COUNT] = {
    "Dashboard", "Vehicles", "Fuel", "Maintenance", "Analytics", "Reports"
};
const char* const SCREEN_SUBTITLES[SCREEN_COUNT] = {
    "Overview of your vehicles and what needs attention",
    "Add, edit and remove your vehicles",
    "Log refuels and see mileage and fuel cost",
    "Oil checks, oil changes and filter changes",
    "Weekly and monthly costs by category",
    "Export a printable summary of a vehicle"
};

const float NAV_TOP = 104.0f;
const float NAV_ITEM_HEIGHT = 42.0f;
const float NAV_ITEM_STEP = 46.0f;

// Width of text drawn with drawUiText, so right-aligned text can be placed.
float measureUiText(const GuiContext& state, const char* text, float size)
{
    const Font& font = (size >= 22.0f) ? state.uiFontBold : state.uiFont;
    if (!IsFontValid(font))
    {
        return static_cast<float>(MeasureText(text, static_cast<int>(size)));
    }
    return MeasureTextEx(font, text, size, 0.0f).x;
}

// A small 20 x 20 icon for each screen, drawn with shapes at (x, y).
void drawNavIcon(int screenIndex, float x, float y, Color c)
{
    switch (screenIndex)
    {
        case 0:     // Dashboard: four tiles
            DrawRectangleRounded(Rectangle{ x, y, 9, 9 }, 0.25f, 4, c);
            DrawRectangleRounded(Rectangle{ x + 11, y, 9, 9 }, 0.25f, 4, c);
            DrawRectangleRounded(Rectangle{ x, y + 11, 9, 9 }, 0.25f, 4, c);
            DrawRectangleRounded(Rectangle{ x + 11, y + 11, 9, 9 }, 0.25f, 4, c);
            break;
        case 1:     // Vehicles: a car
            DrawRectangleRounded(Rectangle{ x + 4, y + 2, 12, 9 }, 0.4f, 6, c);
            DrawRectangleRounded(Rectangle{ x, y + 7, 20, 8 }, 0.3f, 6, c);
            DrawCircle(static_cast<int>(x + 5), static_cast<int>(y + 16), 3.0f, c);
            DrawCircle(static_cast<int>(x + 15), static_cast<int>(y + 16), 3.0f, c);
            break;
        case 2:     // Fuel: a drop
            DrawTriangle(Vector2{ x + 10, y }, Vector2{ x + 4, y + 12 }, Vector2{ x + 16, y + 12 }, c);
            DrawCircle(static_cast<int>(x + 10), static_cast<int>(y + 13), 6.5f, c);
            break;
        case 3:     // Maintenance: a wrench
            DrawLineEx(Vector2{ x + 3, y + 18 }, Vector2{ x + 12, y + 9 }, 4.0f, c);
            DrawRing(Vector2{ x + 14, y + 6 }, 3.0f, 6.0f, 0.0f, 360.0f, 24, c);
            break;
        case 4:     // Analytics: three bars
            DrawRectangle(static_cast<int>(x + 1), static_cast<int>(y + 10), 5, 10, c);
            DrawRectangle(static_cast<int>(x + 8), static_cast<int>(y + 3), 5, 17, c);
            DrawRectangle(static_cast<int>(x + 15), static_cast<int>(y + 7), 5, 13, c);
            break;
        default:    // Reports: a page with lines
            DrawRectangleLinesEx(Rectangle{ x + 3, y, 14, 20 }, 2.0f, c);
            DrawRectangle(static_cast<int>(x + 6), static_cast<int>(y + 6), 8, 2, c);
            DrawRectangle(static_cast<int>(x + 6), static_cast<int>(y + 11), 8, 2, c);
            DrawRectangle(static_cast<int>(x + 6), static_cast<int>(y + 16), 5, 2, c);
            break;
    }
}

// Sidebar navigation: one row per screen. Returns the screen to show.
GuiScreen drawNavigation(const GuiContext& state)
{
    GuiScreen result = state.currentScreen;
    const Vector2 mouse = GetMousePosition();

    for (int i = 0; i < SCREEN_COUNT; i++)
    {
        const Rectangle item{ 12.0f, NAV_TOP + i * NAV_ITEM_STEP, SIDEBAR_WIDTH - 24.0f, NAV_ITEM_HEIGHT };
        const bool isActive = (i == static_cast<int>(state.currentScreen));
        const bool isHover = CheckCollisionPointRec(mouse, item);

        if (isActive)
        {
            DrawRectangleRounded(item, 0.22f, 8, BRAND_BLUE);
        }
        else if (isHover)
        {
            DrawRectangleRounded(item, 0.22f, 8, Color{ 255, 255, 255, 22 });
        }

        const Color contentColor = isActive ? WHITE : SIDEBAR_TEXT;
        drawNavIcon(i, item.x + 14.0f, item.y + 11.0f, contentColor);
        drawUiText(state, SCREEN_NAMES[i], item.x + 46.0f, item.y + 11.0f, 18.0f, contentColor);

        if (isHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            result = static_cast<GuiScreen>(i);
        }
    }

    return result;
}

} // namespace

void drawGui(GuiContext& state)
{
    const float screenWidth = static_cast<float>(GetScreenWidth());
    const float screenHeight = static_cast<float>(GetScreenHeight());
    const int contentWidth = static_cast<int>(screenWidth - SIDEBAR_WIDTH);

    // ----- backgrounds -----
    DrawRectangleGradientV(0, 0, static_cast<int>(screenWidth), static_cast<int>(screenHeight),
                           PAGE_TOP, PAGE_BOTTOM);

    // Faint speedometer rings in the bottom right corner (the same shape as the logo's gauge).
    // They are drawn first, so every screen draws on top of them.
    const Vector2 ringCenter{ screenWidth - 70.0f, screenHeight - 40.0f };
    DrawRing(ringCenter, 250.0f, 290.0f, 180.0f, 270.0f, 64, Color{ PAGE_RING.r, PAGE_RING.g, PAGE_RING.b, 18 });
    DrawRing(ringCenter, 170.0f, 200.0f, 180.0f, 270.0f, 64, Color{ PAGE_RING.r, PAGE_RING.g, PAGE_RING.b, 14 });
    DrawRing(ringCenter, 100.0f, 120.0f, 180.0f, 270.0f, 64, Color{ PAGE_RING.r, PAGE_RING.g, PAGE_RING.b, 10 });

    DrawRectangleGradientV(0, 0, static_cast<int>(SIDEBAR_WIDTH), static_cast<int>(screenHeight),
                           SIDEBAR_TOP, SIDEBAR_BOTTOM);
    DrawRectangleGradientH(static_cast<int>(SIDEBAR_WIDTH), 0, contentWidth, static_cast<int>(TOP_BAR_HEIGHT),
                           WHITE, TOP_BAR_RIGHT);
    DrawRectangle(static_cast<int>(SIDEBAR_WIDTH), static_cast<int>(TOP_BAR_HEIGHT) - 1, contentWidth, 1, TOP_BAR_LINE);
    DrawRectangleGradientH(static_cast<int>(SIDEBAR_WIDTH), 0, contentWidth, 4, BRAND_BLUE, BRAND_TEAL);

    // ----- sidebar: logo (always visible), navigation, footer -----
    drawLogoLockup(state, 16.0f, 20.0f);
    DrawRectangle(16, 84, static_cast<int>(SIDEBAR_WIDTH) - 32, 1, SIDEBAR_LINE);

    const GuiScreen chosen = drawNavigation(state);
    state.currentScreen = chosen;

    const int footerY = static_cast<int>(screenHeight) - 86;
    DrawRectangle(16, footerY, static_cast<int>(SIDEBAR_WIDTH) - 32, 1, SIDEBAR_LINE);
    drawUiText(state, "Never miss an oil check.", 16.0f, static_cast<float>(footerY + 14), 14.0f, SIDEBAR_ACCENT);
    drawUiText(state, "Group Zero Friction", 16.0f, static_cast<float>(footerY + 38), 13.0f, SIDEBAR_MUTED);
    drawUiText(state, "CS-110  |  NUST SEECS", 16.0f, static_cast<float>(footerY + 56), 13.0f, SIDEBAR_MUTED);

    // ----- top bar: current screen, short description, today's date -----
    const int index = static_cast<int>(state.currentScreen);
    drawUiText(state, SCREEN_NAMES[index], SIDEBAR_WIDTH + 28.0f, 10.0f, 24.0f, TOP_BAR_TEXT);
    drawUiText(state, SCREEN_SUBTITLES[index], SIDEBAR_WIDTH + 28.0f, 40.0f, 14.0f, TOP_BAR_MUTED);

    const std::string today = "Today: " + dateToString(getTodayDate());
    const float todayWidth = measureUiText(state, today.c_str(), 16.0f);
    drawUiText(state, today.c_str(), screenWidth - 28.0f - todayWidth, 24.0f, 16.0f, TOP_BAR_MUTED);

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
