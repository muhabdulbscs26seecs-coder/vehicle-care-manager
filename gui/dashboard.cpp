// dashboard.cpp - Start screen: summary cards, load notices, maintenance alerts and vehicle overview.
// Owner: Muhammad Abdullah (per docs/GUI_ARCHITECTURE.md). The rules live in maintenance.h,
// analytics.h and fuel.h. This file only reads them and draws the result.
// Clicking an alert or a vehicle selects that vehicle for the other screens.

#include <cstdio>

#include "gui.h"
#include "visuals.h"
#include "raygui.h"     // no RAYGUI_IMPLEMENTATION here: gui/raygui_impl.cpp provides it
#include "analytics.h"
#include "datetime_utils.h"
#include "fuel.h"
#include "maintenance.h"
#include "vehicles.h"

namespace {

// ----- layout (pixels) -----
const float CARD_Y      = 100.0f;
const float CARD_WIDTH  = 230.0f;
const float CARD_HEIGHT = 100.0f;
const float CARD_GAP    = 14.0f;
const float NOTICE_Y    = 214.0f;       // up to two notice lines
const float HEADER_Y    = 272.0f;       // section headers
const float ROW_Y       = 330.0f;       // first row of each list
const float ROW_HEIGHT  = 38.0f;
const float ROW_STEP    = 44.0f;

const float LEFT_X      = 260.0f;       // alerts column
const float LEFT_WIDTH  = 480.0f;
const float RIGHT_X     = 760.0f;       // vehicles column
const float RIGHT_WIDTH = 480.0f;

const Color OVERDUE_FILL = Color{ 253, 232, 232, 255 };
const Color DUE_FILL     = Color{ 255, 244, 214, 255 };

// Drawn card: label on top, large value below.
void drawCard(const GuiContext& state, float x, const char* label, const char* value, Color valueColor) {
    const Rectangle box{ x, CARD_Y, CARD_WIDTH, CARD_HEIGHT };
    DrawRectangle(static_cast<int>(x) + 2, static_cast<int>(CARD_Y) + 3,
                  static_cast<int>(CARD_WIDTH), static_cast<int>(CARD_HEIGHT), Color{ 0, 0, 0, 14 });   // soft shadow
    DrawRectangleRec(box, WHITE);
    DrawRectangleLinesEx(box, 1.0f, Color{ 226, 231, 238, 255 });
    DrawRectangle(static_cast<int>(x), static_cast<int>(CARD_Y), 5, static_cast<int>(CARD_HEIGHT), valueColor);   // accent strip
    drawUiText(state, label, static_cast<int>(x) + 22, static_cast<int>(CARD_Y) + 14, 16, GRAY);
    drawUiText(state, value, static_cast<int>(x) + 22, static_cast<int>(CARD_Y) + 38, 32, valueColor);
}

// Red for a database that could not be read, orange for damaged lines that were skipped.
void drawNotices(const GuiContext& state) {
    float y = NOTICE_Y;
    if (!state.databaseLoadedOk) {
        drawUiText(state, "The data files could not be read. Changes will NOT be saved when you close the program.",
                 static_cast<int>(LEFT_X), static_cast<int>(y), 18, RED);
        y += 30.0f;
    }
    if (state.skippedLines > 0) {
        char text[160];
        std::snprintf(text, sizeof(text),
                      "%d damaged line(s) were skipped while loading. They are removed on the next save.",
                      state.skippedLines);
        drawUiText(state, text, static_cast<int>(LEFT_X), static_cast<int>(y), 18, ORANGE);
    }
}

// Selects a vehicle when a row is clicked. Returns true when this row was clicked.
bool rowClicked(const Rectangle& row, int vehicleId, GuiContext& state) {
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(GetMousePosition(), row)) {
        state.selectedVehicleId = vehicleId;
        return true;
    }
    return false;
}

// Left column: overdue items first, then due-soon items, as buildAlerts returns them.
void drawAlerts(GuiContext& state, const Alert alerts[], int alertCount) {
    drawUiText(state, "Maintenance alerts", static_cast<int>(LEFT_X), static_cast<int>(HEADER_Y), 22, DARKGRAY);

    if (alertCount == 0) {
        drawEmptyState(state, Rectangle{ LEFT_X, ROW_Y - 10.0f, LEFT_WIDTH, 170.0f }, EmptyIcon::AllClear,
                       "All clear", "No maintenance alerts. Everything is on schedule.");
        return;
    }

    const float bottom = static_cast<float>(GetScreenHeight()) - 20.0f;
    const int visibleRows = static_cast<int>((bottom - ROW_Y) / ROW_STEP);
    const int shown = (alertCount > visibleRows) ? visibleRows - 1 : alertCount;

    for (int i = 0; i < shown; i++) {
        const Alert& alert = alerts[i];
        const int index = findVehicleIndexById(state.db, alert.vehicleId);
        if (index == -1) {
            continue;
        }
        const Vehicle& vehicle = state.db.vehicles[index];
        const Rectangle row{ LEFT_X, ROW_Y + i * ROW_STEP, LEFT_WIDTH, ROW_HEIGHT };
        const bool overdue = (alert.level == ALERT_OVERDUE);

        DrawRectangleRec(row, overdue ? OVERDUE_FILL : DUE_FILL);
        DrawRectangle(static_cast<int>(row.x), static_cast<int>(row.y), 4, static_cast<int>(row.height),
                      overdue ? RED : ORANGE);   // coloured strip on the left
        rowClicked(row, vehicle.id, state);

        char text[160];
        if (overdue) {
            std::snprintf(text, sizeof(text), "%.18s: %s overdue by %d km",
                          vehicle.name.c_str(), serviceTypeName(alert.type), -alert.kmRemaining);
        } else {
            std::snprintf(text, sizeof(text), "%.18s: %s due in %d km",
                          vehicle.name.c_str(), serviceTypeName(alert.type), alert.kmRemaining);
        }
        drawUiText(state, text, static_cast<int>(row.x) + 16, static_cast<int>(row.y) + 10, 18,
                 overdue ? RED : DARKGRAY);
    }

    if (shown < alertCount) {
        char text[96];
        std::snprintf(text, sizeof(text), "+ %d more alert(s): see the Maintenance screen", alertCount - shown);
        drawUiText(state, text, static_cast<int>(LEFT_X), static_cast<int>(ROW_Y) + shown * static_cast<int>(ROW_STEP),
                 16, GRAY);
    }
}

// Right column: one row per vehicle with odometer and average mileage.
void drawVehicles(GuiContext& state) {
    drawUiText(state, "Vehicles", static_cast<int>(RIGHT_X), static_cast<int>(HEADER_Y), 22, DARKGRAY);

    const int x = static_cast<int>(RIGHT_X);
    drawUiText(state, "Name", x + 12, static_cast<int>(ROW_Y) - 24, 15, GRAY);
    drawUiText(state, "Registration", x + 200, static_cast<int>(ROW_Y) - 24, 15, GRAY);
    drawUiText(state, "Odometer", x + 320, static_cast<int>(ROW_Y) - 24, 15, GRAY);
    drawUiText(state, "km/L", x + 420, static_cast<int>(ROW_Y) - 24, 15, GRAY);

    if (state.db.vehicleCount == 0) {
        drawEmptyState(state, Rectangle{ RIGHT_X, ROW_Y - 10.0f, RIGHT_WIDTH, 170.0f }, EmptyIcon::Vehicle,
                       "No vehicles yet", "Add one on the Vehicles screen.");
        return;
    }

    const float bottom = static_cast<float>(GetScreenHeight()) - 20.0f;
    const int visibleRows = static_cast<int>((bottom - ROW_Y) / ROW_STEP);
    const int count = state.db.vehicleCount;
    const int shown = (count > visibleRows) ? visibleRows - 1 : count;

    for (int i = 0; i < shown; i++) {
        const Vehicle& vehicle = state.db.vehicles[i];
        const Rectangle row{ RIGHT_X, ROW_Y + i * ROW_STEP, RIGHT_WIDTH, ROW_HEIGHT };
        const bool selected = (vehicle.id == state.selectedVehicleId);

        DrawRectangleRec(row, selected ? Color{ 225, 240, 252, 255 } : WHITE);
        DrawRectangleLinesEx(row, 1.0f, selected ? DARKBLUE : LIGHTGRAY);
        rowClicked(row, vehicle.id, state);

        // Vehicle type icon on the left, service-status bar along the bottom of the row.
        drawVehicleIcon(vehicle.type, row.x + 10.0f, row.y + 6.0f, 26.0f, selected ? DARKBLUE : GRAY);
        AlertLevel worst = ALERT_OK;
        const float usedShare = vehicleHealth(state.db, vehicle, worst);
        drawHealthBar(Rectangle{ row.x + 12.0f, row.y + row.height - 7.0f, row.width - 24.0f, 4.0f }, usedShare, worst);

        char cell[48];
        std::snprintf(cell, sizeof(cell), "%.15s", vehicle.name.c_str());
        drawUiText(state, cell, x + 46, static_cast<int>(row.y) + 8, 18, DARKGRAY);
        drawUiText(state, vehicle.registration, x + 200, static_cast<int>(row.y) + 10, 18, DARKGRAY);
        std::snprintf(cell, sizeof(cell), "%d km", vehicle.odometerKm);
        drawUiText(state, cell, x + 320, static_cast<int>(row.y) + 10, 18, DARKGRAY);

        double kmPerLitre = 0.0;
        if (calcAverageMileage(state.db, vehicle.id, kmPerLitre)) {
            std::snprintf(cell, sizeof(cell), "%.2f", kmPerLitre);
        } else {
            std::snprintf(cell, sizeof(cell), "-");
        }
        drawUiText(state, cell, x + 420, static_cast<int>(row.y) + 10, 18, DARKGRAY);
    }

    if (shown < count) {
        char text[96];
        std::snprintf(text, sizeof(text), "+ %d more vehicle(s): see the Vehicles screen", count - shown);
        drawUiText(state, text, x, static_cast<int>(ROW_Y) + shown * static_cast<int>(ROW_STEP), 16, GRAY);
    }
}

// Money spent this calendar month across all vehicles (from the analytics logic).
double totalThisMonth(const Database& db, const Date& today) {
    double total = 0.0;
    for (int i = 0; i < db.vehicleCount; i++) {
        double matrix[MAX_PERIODS][EXPENSE_CATEGORY_COUNT] = {};
        buildCostMatrix(db, db.vehicles[i].id, PERIOD_MONTH, today, 1, matrix);
        total += rowTotal(matrix, 0);
    }
    return total;
}

} // namespace

// ----- entry point called by gui.cpp every frame -----

void drawDashboardScreen(GuiContext& state) {
    // Alerts are calculated fresh each frame, so they always match the current data.
    Alert alerts[MAX_ALERTS];
    const int alertCount = buildAlerts(state.db, alerts, MAX_ALERTS);
    int overdue = 0;
    int dueSoon = 0;
    for (int i = 0; i < alertCount; i++) {
        if (alerts[i].level == ALERT_OVERDUE) overdue++;
        else                                  dueSoon++;
    }

    const Date today = getTodayDate();
    const double spent = totalThisMonth(state.db, today);

    char text[64];
    std::snprintf(text, sizeof(text), "%d", state.db.vehicleCount);
    drawCard(state, 260.0f, "Vehicles", text, DARKBLUE);

    std::snprintf(text, sizeof(text), "%d", overdue);
    drawCard(state, 260.0f + (CARD_WIDTH + CARD_GAP), "Overdue", text, overdue > 0 ? RED : DARKGREEN);

    std::snprintf(text, sizeof(text), "%d", dueSoon);
    drawCard(state, 260.0f + 2 * (CARD_WIDTH + CARD_GAP), "Due soon", text, dueSoon > 0 ? ORANGE : DARKGREEN);

    std::snprintf(text, sizeof(text), "Rs %.0f", spent);
    drawCard(state, 260.0f + 3 * (CARD_WIDTH + CARD_GAP), "Spent this month", text, DARKBLUE);

    drawNotices(state);
    drawAlerts(state, alerts, alertCount);
    drawVehicles(state);
}
