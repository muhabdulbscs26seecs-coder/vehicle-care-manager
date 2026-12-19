// fuel_screen.cpp - Refuel form, mileage and history for the selected vehicle.
// Owner: Aliyan Ahmed. The rules live in fuel.h (addFuelLog, calcAverageMileage, calcFuelCostPerKm).
// This file only draws, reads the text boxes and shows the result. It never prints to the console.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "gui.h"
#include "raygui.h"     // no RAYGUI_IMPLEMENTATION here: gui/raygui_impl.cpp provides it
#include "datetime_utils.h"
#include "fuel.h"
#include "vehicles.h"

namespace {

// ----- layout (pixels) -----
const float LIST_X         = 260.0f;   // left panel: vehicle choice
const float LIST_WIDTH     = 260.0f;
const float LIST_TOP       = 140.0f;
const float LIST_STEP      = 40.0f;
const float RIGHT_X        = 540.0f;   // right panel: form, mileage and history
const float LABEL_WIDTH    = 170.0f;
const float FIELD_X        = 720.0f;
const float FIELD_WIDTH    = 240.0f;
const float FIELD_HEIGHT   = 34.0f;
const float HISTORY_TOP    = 602.0f;   // first history row
const float HISTORY_STEP   = 22.0f;

// Text boxes of the refuel form. Each one has its own buffer in FuelScreenData.
enum FuelField { FieldDate, FieldOdometer, FieldLitres, FieldPrice, FieldCount };

// Everything this screen remembers between frames. Lives in state.fuelData.
struct FuelScreenData {
    char dateText[16] = "";
    char odometerText[16] = "";
    char litresText[16] = "";
    char priceText[16] = "";
    bool filledToFull = false;
    int  activeField = -1;              // which text box has the keyboard focus (-1 = none)
    bool messageIsError = false;
    char message[160] = "";
    int  lastVehicleId = -1;            // detects a change of vehicle, to refill the odometer
    bool initialised = false;           // one-time setup on the first frame
    int  listScroll = 0;
    int  historyScroll = 0;
};

// ----- small helpers -----

void setMessage(FuelScreenData& screen, bool isError, const char* text) {
    screen.messageIsError = isError;
    std::snprintf(screen.message, sizeof(screen.message), "%s", text);
}

// True when the text is only digits and has more than 9 of them. Such a number is too large for this form,
// which is a different problem from text that is not a number at all.
bool isTooLongNumber(const char* text) {
    if (std::strlen(text) <= 9) {
        return false;
    }
    for (const char* p = text; *p != '\0'; ++p) {
        if (*p < '0' || *p > '9') {
            return false;
        }
    }
    return true;
}

// Accepts only plain digits, up to 9 of them.
bool parseWholeNumber(const char* text, int& value) {
    if (text[0] == '\0') {
        return false;
    }
    long total = 0;
    for (const char* p = text; *p != '\0'; ++p) {
        if (*p < '0' || *p > '9') {
            return false;
        }
        total = total * 10 + (*p - '0');
        if (total > 999999999L) {
            return false;
        }
    }
    value = static_cast<int>(total);
    return true;
}

// Accepts digits with at most one dot, such as "12", "12.5" or ".5". Must be above 0.
bool parsePositiveDecimal(const char* text, double& value) {
    int digits = 0;
    bool hasDot = false;
    for (const char* p = text; *p != '\0'; ++p) {
        if (*p >= '0' && *p <= '9') {
            digits++;
        } else if (*p == '.' && !hasDot) {
            hasDot = true;
        } else {
            return false;
        }
    }
    if (digits == 0) {
        return false;
    }
    value = std::strtod(text, nullptr);     // the text was checked above, so strtod is safe
    return value > 0.0;
}

char* fieldText(FuelScreenData& screen, int field) {
    switch (field) {
        case FieldDate:     return screen.dateText;
        case FieldOdometer: return screen.odometerText;
        case FieldLitres:   return screen.litresText;
        default:            return screen.priceText;
    }
}

const char* fieldLabel(int field) {
    switch (field) {
        case FieldDate:     return "Date (DD-MM-YYYY)";
        case FieldOdometer: return "Odometer (km)";
        case FieldLitres:   return "Litres added";
        default:            return "Price per litre (Rs)";
    }
}

float fieldY(int field) {
    static const float positions[FieldCount] = { 140.0f, 184.0f, 228.0f, 272.0f };
    return positions[field];
}

Rectangle fieldBox(int field) {
    return Rectangle{ FIELD_X, fieldY(field), FIELD_WIDTH, FIELD_HEIGHT };
}

// Gives keyboard focus to the text box under a click, or to none if the click was elsewhere.
void updateFocus(FuelScreenData& screen) {
    if (!IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        return;
    }
    const Vector2 mouse = GetMousePosition();
    screen.activeField = -1;
    for (int field = 0; field < FieldCount; field++) {
        if (CheckCollisionPointRec(mouse, fieldBox(field))) {
            screen.activeField = field;
        }
    }
}

void setDateToToday(FuelScreenData& screen) {
    const std::string today = dateToString(getTodayDate());
    std::snprintf(screen.dateText, sizeof(screen.dateText), "%s", today.c_str());
}

void fillOdometer(FuelScreenData& screen, int odometerKm) {
    std::snprintf(screen.odometerText, sizeof(screen.odometerText), "%d", odometerKm);
}

// Clears the litres, price and tick box, and sets today's date. The odometer goes back to the vehicle's last reading.
void clearEntry(FuelScreenData& screen, int lastOdometerKm) {
    screen.litresText[0] = '\0';
    screen.priceText[0] = '\0';
    screen.filledToFull = false;
    screen.activeField = -1;
    setDateToToday(screen);
    fillOdometer(screen, lastOdometerKm);
}

// Checks the form, then calls addFuelLog. Each message explains the first problem found.
void saveRefuel(GuiContext& state, FuelScreenData& screen) {
    const int index = findVehicleIndexById(state.db, state.selectedVehicleId);
    if (index == -1) {
        setMessage(screen, true, "Select a vehicle on the left first.");
        return;
    }
    const int lastOdometer = state.db.vehicles[index].odometerKm;

    Date date = {1, 1, 2000};
    if (!parseDate(std::string(screen.dateText), date)) {
        setMessage(screen, true, "Date must be a real date in DD-MM-YYYY format.");
        return;
    }

    if (isTooLongNumber(screen.odometerText)) {
        setMessage(screen, true, "Odometer can have at most 9 digits.");
        return;
    }
    int odometer = 0;
    if (!parseWholeNumber(screen.odometerText, odometer)) {
        setMessage(screen, true, "Odometer must be a whole number of km.");
        return;
    }
    if (odometer < lastOdometer) {
        char text[120];
        std::snprintf(text, sizeof(text), "Odometer cannot be lower than the last reading (%d km).",
                      lastOdometer);
        setMessage(screen, true, text);
        return;
    }

    double litres = 0.0;
    double price = 0.0;
    if (!parsePositiveDecimal(screen.litresText, litres) ||
        !parsePositiveDecimal(screen.priceText, price)) {
        setMessage(screen, true, "Litres and price must be numbers above 0 (use a dot for decimals).");
        return;
    }

    FuelLog log;
    log.vehicleId = state.selectedVehicleId;
    log.date = date;
    log.odometerKm = odometer;
    log.litres = litres;
    log.pricePerLitre = price;
    log.isFullTank = screen.filledToFull;

    if (!addFuelLog(state.db, log)) {
        setMessage(screen, true, "Not saved: the values were rejected.");
        return;
    }

    // Ready for the next fill: same date and tick box, odometer moved on, litres and price cleared.
    screen.litresText[0] = '\0';
    screen.priceText[0] = '\0';
    fillOdometer(screen, odometer);
    screen.historyScroll = 0;           // show the new entry at the top of the history
    setMessage(screen, false, "Refuel saved.");
}

// ----- drawing -----

// Left panel: the vehicles. Clicking one selects it for the whole application.
void drawVehicleChoice(GuiContext& state, FuelScreenData& screen) {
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
            setMessage(screen, false, "");
        }
        if (vehicle.id == state.selectedVehicleId) {
            DrawRectangleLinesEx(rowBox, 3.0f, DARKBLUE);
        }
    }
}

// The refuel form: four text boxes, the tick box, the cost preview, and Save / Clear.
void drawRefuelForm(GuiContext& state, FuelScreenData& screen, const Vehicle& vehicle) {
    drawUiText(state, "New refuel", static_cast<int>(RIGHT_X), 100, 22, DARKGRAY);
    updateFocus(screen);

    for (int field = 0; field < FieldCount; field++) {
        GuiLabel(Rectangle{ RIGHT_X, fieldY(field), LABEL_WIDTH, FIELD_HEIGHT }, fieldLabel(field));
        GuiTextBox(fieldBox(field), fieldText(screen, field), 15, screen.activeField == field);
    }

    GuiCheckBox(Rectangle{ FIELD_X, 316.0f, 24.0f, 24.0f }, "Filled the tank to full",
                &screen.filledToFull);

    // Cost preview: updates as the user types.
    double litres = 0.0;
    double price = 0.0;
    if (parsePositiveDecimal(screen.litresText, litres) && parsePositiveDecimal(screen.priceText, price)) {
        char text[64];
        std::snprintf(text, sizeof(text), "Cost of this fill: Rs %.2f", litres * price);
        drawUiText(state, text, static_cast<int>(RIGHT_X), 356, 20, DARKGRAY);
    } else {
        drawUiText(state, "Cost of this fill: enter litres and price", static_cast<int>(RIGHT_X), 356, 20, GRAY);
    }

    if (GuiButton(Rectangle{ RIGHT_X, 392.0f, 160.0f, 40.0f }, "Save refuel")) {
        saveRefuel(state, screen);
    }
    if (GuiButton(Rectangle{ RIGHT_X + 172.0f, 392.0f, 120.0f, 40.0f }, "Clear")) {
        clearEntry(screen, vehicle.odometerKm);
        setMessage(screen, false, "");
    }

    if (screen.message[0] != '\0') {
        drawUiText(state, screen.message, static_cast<int>(RIGHT_X), 442, 18,
                 screen.messageIsError ? RED : DARKGREEN);
    }
}

// Average mileage and fuel cost per km. Each line explains what is missing when it cannot be calculated.
void drawMileage(const GuiContext& state, int vehicleId) {
    double kmPerLitre = 0.0;
    if (calcAverageMileage(state.db, vehicleId, kmPerLitre)) {
        char text[96];
        std::snprintf(text, sizeof(text), "Average mileage: %.2f km per litre", kmPerLitre);
        drawUiText(state, text, static_cast<int>(RIGHT_X), 476, 20, DARKGRAY);
    } else {
        drawUiText(state, "Average mileage: needs at least two full-tank fills", static_cast<int>(RIGHT_X), 476, 20, GRAY);
    }

    double rsPerKm = 0.0;
    if (calcFuelCostPerKm(state.db, vehicleId, rsPerKm)) {
        char text[96];
        std::snprintf(text, sizeof(text), "Fuel cost: Rs %.2f per km", rsPerKm);
        drawUiText(state, text, static_cast<int>(RIGHT_X), 504, 20, DARKGRAY);
    } else {
        drawUiText(state, "Fuel cost: needs at least two refuels", static_cast<int>(RIGHT_X), 504, 20, GRAY);
    }
}

// Newest-first history of the selected vehicle's refuels, with mouse-wheel scrolling.
void drawHistory(GuiContext& state, FuelScreenData& screen, int vehicleId) {
    const int x = static_cast<int>(RIGHT_X);
    drawUiText(state, "History, newest first", x, 548, 20, DARKGRAY);
    drawUiText(state, "Date", x, 578, 16, GRAY);
    drawUiText(state, "Odometer", x + 110, 578, 16, GRAY);
    drawUiText(state, "Litres", x + 220, 578, 16, GRAY);
    drawUiText(state, "Rs/L", x + 310, 578, 16, GRAY);
    drawUiText(state, "Cost", x + 400, 578, 16, GRAY);
    drawUiText(state, "Full", x + 500, 578, 16, GRAY);

    int total = 0;
    for (int i = 0; i < state.db.fuelLogCount; i++) {
        if (state.db.fuelLogs[i].vehicleId == vehicleId) {
            total++;
        }
    }
    if (total == 0) {
        drawUiText(state, "No refuels recorded for this vehicle yet.", x, static_cast<int>(HISTORY_TOP), 18, GRAY);
        return;
    }

    const float bottom = static_cast<float>(GetScreenHeight()) - 14.0f;
    const int visibleRows = static_cast<int>((bottom - HISTORY_TOP) / HISTORY_STEP);
    const Rectangle area{ RIGHT_X, HISTORY_TOP, 560.0f, bottom - HISTORY_TOP };
    if (CheckCollisionPointRec(GetMousePosition(), area)) {
        screen.historyScroll -= static_cast<int>(GetMouseWheelMove());
    }
    const int maxScroll = (total > visibleRows) ? total - visibleRows : 0;
    if (screen.historyScroll > maxScroll) screen.historyScroll = maxScroll;
    if (screen.historyScroll < 0) screen.historyScroll = 0;

    // Walk from the newest log back to the oldest, and draw the rows that are on screen.
    int rowNumber = 0;
    for (int i = state.db.fuelLogCount - 1; i >= 0; i--) {
        const FuelLog& log = state.db.fuelLogs[i];
        if (log.vehicleId != vehicleId) {
            continue;
        }
        if (rowNumber >= screen.historyScroll && rowNumber < screen.historyScroll + visibleRows) {
            const int y = static_cast<int>(HISTORY_TOP + (rowNumber - screen.historyScroll) * HISTORY_STEP);
            char cell[32];

            const std::string date = dateToString(log.date);
            drawUiText(state, date.c_str(), x, y, 18, DARKGRAY);

            std::snprintf(cell, sizeof(cell), "%d", log.odometerKm);
            drawUiText(state, cell, x + 110, y, 18, DARKGRAY);

            std::snprintf(cell, sizeof(cell), "%.2f", log.litres);
            drawUiText(state, cell, x + 220, y, 18, DARKGRAY);

            std::snprintf(cell, sizeof(cell), "%.2f", log.pricePerLitre);
            drawUiText(state, cell, x + 310, y, 18, DARKGRAY);

            std::snprintf(cell, sizeof(cell), "%.2f", fuelLogCost(log));
            drawUiText(state, cell, x + 400, y, 18, DARKGRAY);

            drawUiText(state, log.isFullTank ? "Yes" : "No", x + 500, y, 18, DARKGRAY);
        }
        rowNumber++;
    }
}

} // namespace

// ----- entry point called by gui.cpp every frame -----

void drawFuelScreen(GuiContext& state) {
    FuelScreenData& screen = screenData<FuelScreenData>(state.fuelData);

    if (!screen.initialised) {
        sortVehiclesByName(state.db);
        sortFuelLogsByDate(state.db);
        setDateToToday(screen);
        screen.initialised = true;
    }

    drawVehicleChoice(state, screen);

    // The list above may have changed the selection, so the index is looked up after it.
    const int index = findVehicleIndexById(state.db, state.selectedVehicleId);
    if (index == -1) {
        screen.lastVehicleId = -1;
        drawUiText(state, "Choose a vehicle on the left to record its refuels.",
                 static_cast<int>(RIGHT_X), 140, 20, GRAY);
        return;
    }

    // A newly chosen vehicle starts with its last known odometer reading.
    if (screen.lastVehicleId != state.selectedVehicleId) {
        screen.lastVehicleId = state.selectedVehicleId;
        clearEntry(screen, state.db.vehicles[index].odometerKm);
        screen.historyScroll = 0;
        setMessage(screen, false, "");
    }

    const Vehicle& vehicle = state.db.vehicles[index];
    drawRefuelForm(state, screen, vehicle);
    drawMileage(state, state.selectedVehicleId);
    drawHistory(state, screen, state.selectedVehicleId);
}
