// maintenance_screen.cpp - Service status, record-a-service form and history for the selected vehicle.
// Owner: Arham Imran (per docs/GUI_ARCHITECTURE.md). The rules live in maintenance.h
// (addServiceRecord, kmUntilDue, getAlertLevel, lastServiceDate, lastServiceOdometer).
// This file only draws, reads the text boxes and shows the result. It never prints to the console.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "gui.h"
#include "raygui.h"     // no RAYGUI_IMPLEMENTATION here: gui/raygui_impl.cpp provides it
#include "datetime_utils.h"
#include "maintenance.h"
#include "vehicles.h"

namespace {

// ----- layout (pixels) -----
const float LIST_X       = 260.0f;     // left panel: vehicle choice (same as the other screens)
const float LIST_WIDTH   = 260.0f;
const float LIST_TOP     = 140.0f;
const float LIST_STEP    = 40.0f;
const float RIGHT_X      = 540.0f;     // right panel
const float LABEL_WIDTH  = 170.0f;
const float FIELD_X      = 720.0f;
const float FIELD_WIDTH  = 240.0f;
const float FIELD_HEIGHT = 34.0f;
const float HISTORY_TOP  = 630.0f;
const float HISTORY_STEP = 22.0f;

// Text boxes of the service form. Each one has its own buffer in MaintenanceScreenData.
enum MaintenanceField { FieldDate, FieldOdometer, FieldCost, FieldNotes, FieldCount };

// Everything this screen remembers between frames. Lives in state.maintenanceData.
struct MaintenanceScreenData {
    char dateText[16] = "";
    char odometerText[16] = "";
    char costText[16] = "";
    char notesText[64] = "";
    int  typeIndex = 0;                 // 0 oil change, 1 oil level check, 2 filter change
    int  activeField = -1;              // which text box has the keyboard focus (-1 = none)
    bool messageIsError = false;
    char message[160] = "";
    int  lastVehicleId = -1;            // detects a change of vehicle, to refill the form
    bool initialised = false;
    int  listScroll = 0;
    int  historyScroll = 0;
};

// ----- small helpers -----

void setMessage(MaintenanceScreenData& screen, bool isError, const char* text) {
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

// Cost in rupees: empty means 0 (a level check can be free), otherwise digits with at most one dot.
bool parseCost(const char* text, double& value) {
    if (text[0] == '\0') {
        value = 0.0;
        return true;
    }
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
    return value >= 0.0;
}

ServiceType typeFromIndex(int index) {
    switch (index) {
        case 1:  return SERVICE_OIL_LEVEL_CHECK;
        case 2:  return SERVICE_FILTER_CHANGE;
        default: return SERVICE_OIL_CHANGE;
    }
}

char* fieldText(MaintenanceScreenData& screen, int field) {
    switch (field) {
        case FieldDate:     return screen.dateText;
        case FieldOdometer: return screen.odometerText;
        case FieldCost:     return screen.costText;
        default:            return screen.notesText;
    }
}

int fieldSize(int field) {
    return (field == FieldNotes) ? 63 : 15;
}

const char* fieldLabel(int field) {
    switch (field) {
        case FieldDate:     return "Date (DD-MM-YYYY)";
        case FieldOdometer: return "Odometer (km)";
        case FieldCost:     return "Cost (Rs, 0 if free)";
        default:            return "Notes";
    }
}

float fieldY(int field) {
    static const float positions[FieldCount] = { 282.0f, 322.0f, 362.0f, 442.0f };
    return positions[field];
}

Rectangle fieldBox(int field) {
    const float width = (field == FieldNotes) ? 380.0f : FIELD_WIDTH;
    return Rectangle{ FIELD_X, fieldY(field), width, FIELD_HEIGHT };
}

// Gives keyboard focus to the text box under a click, or to none if the click was elsewhere.
void updateFocus(MaintenanceScreenData& screen) {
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

void setDateToToday(MaintenanceScreenData& screen) {
    const std::string today = dateToString(getTodayDate());
    std::snprintf(screen.dateText, sizeof(screen.dateText), "%s", today.c_str());
}

void fillOdometer(MaintenanceScreenData& screen, int odometerKm) {
    std::snprintf(screen.odometerText, sizeof(screen.odometerText), "%d", odometerKm);
}

// Clears the cost and notes, sets today's date, and starts the odometer at the vehicle's last reading.
void clearEntry(MaintenanceScreenData& screen, int lastOdometerKm) {
    screen.costText[0] = '\0';
    screen.notesText[0] = '\0';
    screen.typeIndex = 0;
    screen.activeField = -1;
    setDateToToday(screen);
    fillOdometer(screen, lastOdometerKm);
}

// Checks the form, then calls addServiceRecord. Each message explains the first problem found.
void saveService(GuiContext& state, MaintenanceScreenData& screen) {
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

    double cost = 0.0;
    if (!parseCost(screen.costText, cost)) {
        setMessage(screen, true, "Cost must be a number of rupees (use a dot for decimals).");
        return;
    }

    if (std::strchr(screen.notesText, FIELD_SEPARATOR) != nullptr) {
        setMessage(screen, true, "Notes cannot contain the '|' character.");
        return;
    }

    ServiceRecord record;
    record.vehicleId = state.selectedVehicleId;
    record.date = date;
    record.odometerKm = odometer;
    record.type = typeFromIndex(screen.typeIndex);
    record.cost = cost;
    record.notes = screen.notesText;

    if (!addServiceRecord(state.db, record)) {
        setMessage(screen, true, "Not saved: the values were rejected.");
        return;
    }

    // Ready for the next service: same date and type, odometer moved on, cost and notes cleared.
    screen.costText[0] = '\0';
    screen.notesText[0] = '\0';
    fillOdometer(screen, odometer);
    screen.historyScroll = 0;
    setMessage(screen, false, "Service recorded.");
}

// ----- drawing -----

// Left panel: the vehicles. Clicking one selects it for the whole application.
void drawVehicleChoice(GuiContext& state, MaintenanceScreenData& screen) {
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

// Status of each service type for this vehicle: last done, odometer, and what is left.
void drawStatus(const GuiContext& state, const Vehicle& vehicle) {
    drawUiText(state, "Service status", static_cast<int>(RIGHT_X), 100, 22, DARKGRAY);
    const int x = static_cast<int>(RIGHT_X);
    drawUiText(state, "Service", x, 132, 16, GRAY);
    drawUiText(state, "Last done", x + 180, 132, 16, GRAY);
    drawUiText(state, "Odometer", x + 300, 132, 16, GRAY);
    drawUiText(state, "Status", x + 410, 132, 16, GRAY);

    for (int t = 0; t < SERVICE_TYPE_COUNT; t++) {
        const ServiceType type = static_cast<ServiceType>(t);
        const int y = 154 + t * 26;
        char cell[80];

        drawUiText(state, serviceTypeName(type), x, y, 18, DARKGRAY);

        Date last = {1, 1, 2000};
        if (lastServiceDate(state.db, vehicle.id, type, last)) {
            drawUiText(state, dateToString(last).c_str(), x + 180, y, 18, DARKGRAY);
        } else {
            drawUiText(state, "never", x + 180, y, 18, GRAY);
        }

        const int odometer = lastServiceOdometer(state.db, vehicle.id, type);
        if (odometer >= 0) {
            std::snprintf(cell, sizeof(cell), "%d km", odometer);
            drawUiText(state, cell, x + 300, y, 18, DARKGRAY);
        } else {
            drawUiText(state, "-", x + 300, y, 18, GRAY);
        }

        const int kmLeft = kmUntilDue(state.db, vehicle, type);
        const AlertLevel level = getAlertLevel(kmLeft);
        if (level == ALERT_OVERDUE) {
            std::snprintf(cell, sizeof(cell), "overdue by %d km", -kmLeft);
            drawUiText(state, cell, x + 410, y, 18, RED);
        } else if (level == ALERT_DUE_SOON) {
            std::snprintf(cell, sizeof(cell), "due in %d km", kmLeft);
            drawUiText(state, cell, x + 410, y, 18, ORANGE);
        } else {
            std::snprintf(cell, sizeof(cell), "OK, %d km left", kmLeft);
            drawUiText(state, cell, x + 410, y, 18, DARKGREEN);
        }
    }
}

// The service form: date, odometer, type, cost, notes, and Save / Clear.
void drawServiceForm(GuiContext& state, MaintenanceScreenData& screen, const Vehicle& vehicle) {
    drawUiText(state, "Record a service", static_cast<int>(RIGHT_X), 246, 22, DARKGRAY);
    updateFocus(screen);

    for (int field = 0; field < FieldCount; field++) {
        GuiLabel(Rectangle{ RIGHT_X, fieldY(field), LABEL_WIDTH, FIELD_HEIGHT }, fieldLabel(field));
        GuiTextBox(fieldBox(field), fieldText(screen, field), fieldSize(field),
                   screen.activeField == field);
    }

    GuiLabel(Rectangle{ RIGHT_X, 402.0f, LABEL_WIDTH, FIELD_HEIGHT }, "Service");
    // raygui gives EACH toggle the full width of the group, so the width here is one toggle.
    GuiToggleGroup(Rectangle{ FIELD_X, 402.0f, 120.0f, FIELD_HEIGHT },
                   "Oil change;Oil level check;Filter change", &screen.typeIndex);

    if (GuiButton(Rectangle{ RIGHT_X, 496.0f, 160.0f, 40.0f }, "Save service")) {
        saveService(state, screen);
    }
    if (GuiButton(Rectangle{ RIGHT_X + 172.0f, 496.0f, 120.0f, 40.0f }, "Clear")) {
        clearEntry(screen, vehicle.odometerKm);
        setMessage(screen, false, "");
    }

    if (screen.message[0] != '\0') {
        drawUiText(state, screen.message, static_cast<int>(RIGHT_X), 546, 18,
                 screen.messageIsError ? RED : DARKGREEN);
    }
}

// Services recorded for this vehicle, most recent entries first, with mouse-wheel scrolling.
void drawHistory(GuiContext& state, MaintenanceScreenData& screen, int vehicleId) {
    const int x = static_cast<int>(RIGHT_X);
    drawUiText(state, "History, most recent entries first", x, 582, 20, DARKGRAY);
    drawUiText(state, "Date", x, 610, 16, GRAY);
    drawUiText(state, "Service", x + 110, 610, 16, GRAY);
    drawUiText(state, "Odometer", x + 260, 610, 16, GRAY);
    drawUiText(state, "Cost", x + 370, 610, 16, GRAY);
    drawUiText(state, "Notes", x + 460, 610, 16, GRAY);

    int total = 0;
    for (int i = 0; i < state.db.serviceRecordCount; i++) {
        if (state.db.serviceRecords[i].vehicleId == vehicleId) {
            total++;
        }
    }
    if (total == 0) {
        drawUiText(state, "No services recorded for this vehicle yet.", x, static_cast<int>(HISTORY_TOP), 18, GRAY);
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

    int rowNumber = 0;
    for (int i = state.db.serviceRecordCount - 1; i >= 0; i--) {
        const ServiceRecord& record = state.db.serviceRecords[i];
        if (record.vehicleId != vehicleId) {
            continue;
        }
        if (rowNumber >= screen.historyScroll && rowNumber < screen.historyScroll + visibleRows) {
            const int y = static_cast<int>(HISTORY_TOP + (rowNumber - screen.historyScroll) * HISTORY_STEP);
            char cell[64];

            drawUiText(state, dateToString(record.date).c_str(), x, y, 18, DARKGRAY);
            drawUiText(state, serviceTypeName(record.type), x + 110, y, 18, DARKGRAY);

            std::snprintf(cell, sizeof(cell), "%d km", record.odometerKm);
            drawUiText(state, cell, x + 260, y, 18, DARKGRAY);

            std::snprintf(cell, sizeof(cell), "Rs %.0f", record.cost);
            drawUiText(state, cell, x + 370, y, 18, DARKGRAY);

            std::snprintf(cell, sizeof(cell), "%.28s", record.notes.c_str());
            drawUiText(state, cell, x + 460, y, 18, DARKGRAY);
        }
        rowNumber++;
    }
}

} // namespace

// ----- entry point called by gui.cpp every frame -----

void drawMaintenanceScreen(GuiContext& state) {
    MaintenanceScreenData& screen = screenData<MaintenanceScreenData>(state.maintenanceData);

    if (!screen.initialised) {
        sortVehiclesByName(state.db);
        setDateToToday(screen);
        screen.initialised = true;
    }

    drawVehicleChoice(state, screen);

    // The list above may have changed the selection, so the index is looked up after it.
    const int index = findVehicleIndexById(state.db, state.selectedVehicleId);
    if (index == -1) {
        screen.lastVehicleId = -1;
        drawUiText(state, "Choose a vehicle on the left to see its service status.",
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
    drawStatus(state, vehicle);
    drawServiceForm(state, screen, vehicle);
    drawHistory(state, screen, state.selectedVehicleId);
}
