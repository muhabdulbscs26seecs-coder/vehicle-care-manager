// analytics_screen.cpp - Weekly / monthly cost table and bar chart for the selected vehicle.
// Owner: Arham Imran (per docs/GUI_ARCHITECTURE.md). The rules live in analytics.h.
// This file only draws and shows the result. It never prints to the console.

#include <cstdio>
#include <cstring>

#include "gui.h"
#include "raygui.h"     // no RAYGUI_IMPLEMENTATION here: gui/raygui_impl.cpp provides it
#include "analytics.h"
#include "datetime_utils.h"
#include "vehicles.h"

namespace {

// ----- layout (pixels) -----
const float LIST_X       = 260.0f;     // left panel: vehicle choice (same as the Fuel screen)
const float LIST_WIDTH   = 260.0f;
const float LIST_TOP     = 140.0f;
const float LIST_STEP    = 40.0f;
const float RIGHT_X      = 540.0f;     // right panel: controls, table and chart
const float TABLE_TOP    = 250.0f;     // first period row
const float TABLE_STEP   = 26.0f;
const float CHART_LEFT   = 540.0f;
const float CHART_BOTTOM = 756.0f;     // baseline of the bars
const float CHART_HEIGHT = 200.0f;     // height of the tallest bar
const float CHART_WIDTH  = 660.0f;

const char* MONTH_NAMES[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

// Everything this screen remembers between frames. Lives in state.analyticsData.
struct AnalyticsScreenData {
    int  periodIndex = 0;       // 0 = weekly, 1 = monthly
    int  countIndex = 1;        // 0 = 4 periods, 1 = 6 periods, 2 = 8 periods
    int  listScroll = 0;
    bool initialised = false;
};

// ----- helpers -----

int periodCountFromIndex(int index) {
    static const int counts[3] = { 4, 6, 8 };
    return counts[index];
}

PeriodType periodTypeFromIndex(int index) {
    return (index == 1) ? PERIOD_MONTH : PERIOD_WEEK;
}

// Short label for the table and chart: "wk 14-12" for weeks, "Dec 26" for months.
void periodLabel(PeriodType type, const Date& start, char* out, int size) {
    if (type == PERIOD_WEEK) {
        std::snprintf(out, size, "wk %02d-%02d", start.day, start.month);
    } else {
        std::snprintf(out, size, "%s %02d", MONTH_NAMES[start.month - 1], start.year % 100);
    }
}

// Table cell for the change against the previous period: "+12.5%", "-3.0%", "n/a" or "-".
void changeLabel(const double rowTotals[], int row, int count, char* out, int size) {
    if (row == count - 1) {
        std::snprintf(out, size, "-");          // the earlier period is not in the table
        return;
    }
    double change = 0.0;
    if (percentChange(rowTotals[row + 1], rowTotals[row], change)) {
        std::snprintf(out, size, "%+.1f%%", change);
    } else {
        std::snprintf(out, size, "n/a");        // previous period cost nothing
    }
}

// ----- drawing -----

// Left panel: the vehicles. Clicking one selects it for the whole application.
void drawVehicleChoice(GuiContext& state, AnalyticsScreenData& screen) {
    drawUiText(state, "Vehicle", static_cast<int>(LIST_X), 100, 22, DARKGRAY);

    const int count = state.db.vehicleCount;
    if (count == 0) {
        drawUiText(state, "No vehicles yet.", static_cast<int>(LIST_X), static_cast<int>(LIST_TOP), 18, GRAY);
        drawUiText(state, "Add one on the Vehicles screen.", static_cast<int>(LIST_X),
                 static_cast<int>(LIST_TOP) + 26, 18, GRAY);
        return;
    }

    const float bottom = static_cast<float>(GetScreenHeight()) - 30.0f;
    const int visibleRows = static_cast<int>((bottom - LIST_TOP) / LIST_STEP);
    const Rectangle listArea{ LIST_X, LIST_TOP, LIST_WIDTH, bottom - LIST_TOP };

    if (CheckCollisionPointRec(GetMousePosition(), listArea)) {
        screen.listScroll -= static_cast<int>(GetMouseWheelMove());
    }
    const int maxScroll = (count > visibleRows) ? count - visibleRows : 0;
    if (screen.listScroll > maxScroll) screen.listScroll = maxScroll;
    if (screen.listScroll < 0) screen.listScroll = 0;

    for (int row = 0; row < visibleRows && screen.listScroll + row < count; row++) {
        const Vehicle& vehicle = state.db.vehicles[screen.listScroll + row];
        const Rectangle rowBox{ LIST_X, LIST_TOP + row * LIST_STEP, LIST_WIDTH, 34.0f };

        char label[64];
        std::snprintf(label, sizeof(label), "%.36s", vehicle.name.c_str());
        if (GuiButton(rowBox, label)) {
            state.selectedVehicleId = vehicle.id;
        }
        if (vehicle.id == state.selectedVehicleId) {
            DrawRectangleLinesEx(rowBox, 3.0f, DARKBLUE);
        }
    }
}

// The two choices above the table: weekly or monthly, and how many periods to show.
void drawControls(const GuiContext& state, AnalyticsScreenData& screen) {
    drawUiText(state, "Costs", static_cast<int>(RIGHT_X), 100, 22, DARKGRAY);
    // raygui gives EACH toggle the full width of the group, so the width here is one toggle.
    GuiToggleGroup(Rectangle{ RIGHT_X, 136.0f, 110.0f, 36.0f }, "Weekly;Monthly", &screen.periodIndex);
    GuiToggleGroup(Rectangle{ RIGHT_X + 240.0f, 136.0f, 110.0f, 36.0f },
                   "4 periods;6 periods;8 periods", &screen.countIndex);
}

// Table header and one row per period: each category, the total and the change from the previous period.
void drawTable(const GuiContext& state, const double matrix[MAX_PERIODS][EXPENSE_CATEGORY_COUNT],
               const double rowTotals[], PeriodType type, const Date& today, int count) {
    const int x = static_cast<int>(RIGHT_X);
    const int categoryX[EXPENSE_CATEGORY_COUNT] = { 660, 740, 820, 900, 980 };
    const int totalX = 1060;
    const int changeX = 1140;

    drawUiText(state, "Period", x, 222, 16, GRAY);
    for (int col = 0; col < EXPENSE_CATEGORY_COUNT; col++) {
        drawUiText(state, categoryName(static_cast<ExpenseCategory>(col)), categoryX[col], 222, 16, GRAY);
    }
    drawUiText(state, "Total", totalX, 222, 16, GRAY);
    drawUiText(state, "Change", changeX, 222, 16, GRAY);

    for (int row = 0; row < count; row++) {
        const int y = static_cast<int>(TABLE_TOP + row * TABLE_STEP);
        const Date start = periodStart(today, type, row);

        char cell[32];
        periodLabel(type, start, cell, sizeof(cell));
        drawUiText(state, cell, x, y, 18, row == 0 ? DARKBLUE : DARKGRAY);   // row 0 is the current period

        for (int col = 0; col < EXPENSE_CATEGORY_COUNT; col++) {
            std::snprintf(cell, sizeof(cell), "%.0f", matrix[row][col]);
            drawUiText(state, cell, categoryX[col], y, 18, DARKGRAY);
        }

        std::snprintf(cell, sizeof(cell), "%.0f", rowTotals[row]);
        drawUiText(state, cell, totalX, y, 18, DARKGRAY);

        changeLabel(rowTotals, row, count, cell, sizeof(cell));
        Color changeColor = DARKGRAY;
        if (row < count - 1 && rowTotals[row + 1] != 0.0) {
            changeColor = (rowTotals[row] > rowTotals[row + 1]) ? RED : DARKGREEN;
        }
        drawUiText(state, cell, changeX, y, 18, changeColor);
    }
}

// Bar chart of the period totals: oldest period on the left, the current one on the right.
void drawChart(const GuiContext& state, const double rowTotals[], PeriodType type, const Date& today, int count) {
    drawUiText(state, "Total cost per period", static_cast<int>(CHART_LEFT), 478, 20, DARKGRAY);

    double largest = 0.0;
    for (int row = 0; row < count; row++) {
        if (rowTotals[row] > largest) {
            largest = rowTotals[row];
        }
    }
    if (largest <= 0.0) {
        drawUiText(state, "No costs recorded for this vehicle in these periods.",
                 static_cast<int>(CHART_LEFT), 520, 18, GRAY);
        return;
    }

    const float slot = CHART_WIDTH / static_cast<float>(count);
    const float barWidth = slot * 0.6f;
    for (int row = 0; row < count; row++) {
        const int position = count - 1 - row;             // oldest on the left
        const float barHeight = static_cast<float>(rowTotals[row] / largest) * CHART_HEIGHT;
        const float left = CHART_LEFT + position * slot + (slot - barWidth) / 2.0f;
        const Color barColor = (row == 0) ? Color{ 40, 100, 180, 255 } : Color{ 150, 185, 225, 255 };
        if (barHeight > 0.0f) {
            DrawRectangleRec(Rectangle{ left, CHART_BOTTOM - barHeight, barWidth, barHeight }, barColor);
        }

        char label[32];
        periodLabel(type, periodStart(today, type, row), label, sizeof(label));
        drawUiText(state, label, static_cast<int>(left), static_cast<int>(CHART_BOTTOM) + 6, 14, DARKGRAY);
    }
    DrawLine(static_cast<int>(CHART_LEFT), static_cast<int>(CHART_BOTTOM),
             static_cast<int>(CHART_LEFT + CHART_WIDTH), static_cast<int>(CHART_BOTTOM), GRAY);
}

} // namespace

// ----- entry point called by gui.cpp every frame -----

void drawAnalyticsScreen(GuiContext& state) {
    AnalyticsScreenData& screen = screenData<AnalyticsScreenData>(state.analyticsData);
    if (!screen.initialised) {
        sortVehiclesByName(state.db);
        screen.initialised = true;
    }

    drawVehicleChoice(state, screen);

    // The list above may have changed the selection, so the index is looked up after it.
    const int index = findVehicleIndexById(state.db, state.selectedVehicleId);
    if (index == -1) {
        drawUiText(state, "Choose a vehicle on the left to see its costs.",
                 static_cast<int>(RIGHT_X), 140, 20, GRAY);
        return;
    }

    drawControls(state, screen);

    const PeriodType type = periodTypeFromIndex(screen.periodIndex);
    const int count = periodCountFromIndex(screen.countIndex);
    const Date today = getTodayDate();

    // Business logic from analytics.h: one row per period, one column per category.
    double matrix[MAX_PERIODS][EXPENSE_CATEGORY_COUNT];
    buildCostMatrix(state.db, state.selectedVehicleId, type, today, count, matrix);

    double rowTotals[MAX_PERIODS];
    for (int row = 0; row < count; row++) {
        rowTotals[row] = rowTotal(matrix, row);
    }

    // Summary line: this period, and the sum over every period shown.
    char summary[160];
    std::snprintf(summary, sizeof(summary), "Current period: Rs %.2f     Total over %d periods: Rs %.2f",
                  rowTotals[0], count, sumRecursive(rowTotals, 0, count));
    drawUiText(state, summary, static_cast<int>(RIGHT_X), 186, 20, DARKGRAY);

    drawTable(state, matrix, rowTotals, type, today, count);
    drawChart(state, rowTotals, type, today, count);
}
