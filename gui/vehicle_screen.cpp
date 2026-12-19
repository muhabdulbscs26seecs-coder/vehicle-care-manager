// vehicle_screen.cpp - Vehicle list, details, and add / edit / remove forms.
// Owner: Aliyan Ahmed. The rules live in vehicles.h (addVehicle, editVehicle, removeVehicle).
// This file only draws, reads the text boxes and shows the result. It never prints to the console.

#include <cstdio>
#include <cstring>

#include "gui.h"
#include "visuals.h"
#include "raygui.h"     // no RAYGUI_IMPLEMENTATION here: gui/raygui_impl.cpp provides it
#include "vehicles.h"

namespace {

// ----- layout (pixels) -----
const float LIST_X        = 260.0f;   // left panel: vehicle list
const float LIST_WIDTH    = 320.0f;
const float LIST_TOP      = 150.0f;   // first row under the "Add vehicle" button
const float ROW_STEP      = 44.0f;
const float RIGHT_X       = 610.0f;   // right panel: details or form
const float LABEL_WIDTH   = 180.0f;
const float FIELD_X       = RIGHT_X + 190.0f;
const float FIELD_WIDTH   = 300.0f;
const float FIELD_HEIGHT  = 36.0f;
const float MESSAGE_Y     = 520.0f;
const float BUTTON_Y      = 570.0f;

enum class VehicleMode { View, Add, Edit };

// Text fields of the form. Each one has its own buffer below.
enum VehicleField {
    FieldName,
    FieldRegistration,
    FieldOdometer,
    FieldOilChange,
    FieldOilCheck,
    FieldFilter,
    FieldCount
};

// Everything this screen remembers between frames. Lives in state.vehicleData.
struct VehicleScreenData {
    VehicleMode mode = VehicleMode::View;
    bool listNeedsSort = true;          // sort the list again after add / edit / remove
    int  listScroll = 0;                // index of the first visible vehicle
    int  activeField = -1;              // which text box has the keyboard focus (-1 = none)
    bool confirmRemove = false;
    bool messageIsError = false;
    char message[160] = "";

    char nameText[64] = "";
    char registrationText[MAX_REG_LEN] = "";
    char odometerText[16] = "";
    char oilChangeText[16] = "";
    char oilCheckText[16] = "";
    char filterText[16] = "";
    int  typeIndex = 0;                 // 0 = motorcycle, 1 = car
    int  fuelIndex = 0;                 // 0 petrol, 1 diesel, 2 CNG, 3 hybrid
};

// ----- small helpers -----

void setMessage(VehicleScreenData& screen, bool isError, const char* text) {
    screen.messageIsError = isError;
    std::snprintf(screen.message, sizeof(screen.message), "%s", text);
}

VehicleType typeFromIndex(int index) {
    return (index == 1) ? VEHICLE_CAR : VEHICLE_BIKE;
}

FuelType fuelFromIndex(int index) {
    switch (index) {
        case 1:  return FUEL_DIESEL;
        case 2:  return FUEL_CNG;
        case 3:  return FUEL_HYBRID;
        default: return FUEL_PETROL;
    }
}

const char* typeLabel(VehicleType type) {
    return (type == VEHICLE_CAR) ? "Car" : "Motorcycle";
}

const char* fuelLabel(FuelType fuel) {
    switch (fuel) {
        case FUEL_DIESEL: return "Diesel";
        case FUEL_CNG:    return "CNG";
        case FUEL_HYBRID: return "Hybrid";
        default:          return "Petrol";
    }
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

// Accepts only plain digits, up to 9 of them. Returns false for empty or other text.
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

char* fieldText(VehicleScreenData& screen, int field) {
    switch (field) {
        case FieldName:         return screen.nameText;
        case FieldRegistration: return screen.registrationText;
        case FieldOdometer:     return screen.odometerText;
        case FieldOilChange:    return screen.oilChangeText;
        case FieldOilCheck:     return screen.oilCheckText;
        default:                return screen.filterText;
    }
}

int fieldSize(int field) {
    return (field == FieldName) ? 63 : (field == FieldRegistration ? MAX_REG_LEN - 1 : 15);
}

const char* fieldLabel(int field) {
    switch (field) {
        case FieldName:         return "Name";
        case FieldRegistration: return "Registration";
        case FieldOdometer:     return "Odometer (km)";
        case FieldOilChange:    return "Oil change every (km)";
        case FieldOilCheck:     return "Oil check every (km)";
        default:                return "Filter every (km)";
    }
}

// Vertical position of each text box. Type and fuel are toggle groups between them.
float fieldY(int field) {
    static const float positions[FieldCount] = { 150.0f, 194.0f, 326.0f, 370.0f, 414.0f, 458.0f };
    return positions[field];
}

Rectangle fieldBox(int field) {
    return Rectangle{ FIELD_X, fieldY(field), FIELD_WIDTH, FIELD_HEIGHT };
}

// Gives keyboard focus to the text box under a click, or to no box if the click was elsewhere.
void updateFocus(VehicleScreenData& screen) {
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

void clearForm(VehicleScreenData& screen) {
    screen.nameText[0] = '\0';
    screen.registrationText[0] = '\0';
    screen.odometerText[0] = '\0';
    screen.oilChangeText[0] = '\0';
    screen.oilCheckText[0] = '\0';
    screen.filterText[0] = '\0';
    screen.typeIndex = 0;
    screen.fuelIndex = 0;
    screen.activeField = -1;
}

// Copies a stored vehicle into the form buffers, for editing.
void loadForm(VehicleScreenData& screen, const Vehicle& vehicle) {
    std::snprintf(screen.nameText, sizeof(screen.nameText), "%s", vehicle.name.c_str());
    std::snprintf(screen.registrationText, sizeof(screen.registrationText), "%s", vehicle.registration);
    std::snprintf(screen.odometerText, sizeof(screen.odometerText), "%d", vehicle.odometerKm);
    std::snprintf(screen.oilChangeText, sizeof(screen.oilChangeText), "%d", vehicle.oilChangeIntervalKm);
    std::snprintf(screen.oilCheckText, sizeof(screen.oilCheckText), "%d", vehicle.oilCheckIntervalKm);
    std::snprintf(screen.filterText, sizeof(screen.filterText), "%d", vehicle.filterIntervalKm);
    screen.typeIndex = (vehicle.type == VEHICLE_CAR) ? 1 : 0;
    switch (vehicle.fuelType) {
        case FUEL_DIESEL: screen.fuelIndex = 1; break;
        case FUEL_CNG:    screen.fuelIndex = 2; break;
        case FUEL_HYBRID: screen.fuelIndex = 3; break;
        default:          screen.fuelIndex = 0; break;
    }
    screen.activeField = -1;
}

// ----- actions -----

void startAdd(GuiContext& state, VehicleScreenData& screen) {
    state.selectedVehicleId = -1;
    clearForm(screen);
    screen.mode = VehicleMode::Add;
    setMessage(screen, false, "");
}

void startEdit(GuiContext& state, VehicleScreenData& screen) {
    const int index = findVehicleIndexById(state.db, state.selectedVehicleId);
    if (index == -1) {
        setMessage(screen, true, "That vehicle no longer exists.");
        return;
    }
    loadForm(screen, state.db.vehicles[index]);
    screen.mode = VehicleMode::Edit;
    setMessage(screen, false, "");
}

// Checks the form, then calls addVehicle or editVehicle. Messages explain the first problem found.
void saveForm(GuiContext& state, VehicleScreenData& screen) {
    if (screen.nameText[0] == '\0') {
        setMessage(screen, true, "Enter a vehicle name.");
        return;
    }
    if (std::strchr(screen.nameText, FIELD_SEPARATOR) != nullptr) {
        setMessage(screen, true, "The name cannot contain the '|' character.");
        return;
    }
    if (!isValidRegistration(screen.registrationText)) {
        setMessage(screen, true, "Registration: 1 to 15 letters, digits or '-' only.");
        return;
    }

    const int editingId = (screen.mode == VehicleMode::Edit) ? state.selectedVehicleId : -1;
    const int sameIndex = findVehicleIndexByRegistration(state.db, screen.registrationText);
    if (sameIndex != -1 && state.db.vehicles[sameIndex].id != editingId) {
        setMessage(screen, true, "Another vehicle already uses this registration.");
        return;
    }

    if (isTooLongNumber(screen.odometerText) || isTooLongNumber(screen.oilChangeText) ||
        isTooLongNumber(screen.oilCheckText) || isTooLongNumber(screen.filterText)) {
        setMessage(screen, true, "Odometer and intervals can have at most 9 digits.");
        return;
    }
    int odometer = 0;
    int oilChange = 0;
    int oilCheck = 0;
    int filter = 0;
    if (!parseWholeNumber(screen.odometerText, odometer) ||
        !parseWholeNumber(screen.oilChangeText, oilChange) ||
        !parseWholeNumber(screen.oilCheckText, oilCheck) ||
        !parseWholeNumber(screen.filterText, filter)) {
        setMessage(screen, true, "Odometer and intervals must be whole numbers.");
        return;
    }

    Vehicle vehicle;
    vehicle.id = 0;                      // addVehicle and editVehicle manage the id
    vehicle.name = screen.nameText;
    std::snprintf(vehicle.registration, sizeof(vehicle.registration), "%s", screen.registrationText);
    vehicle.type = typeFromIndex(screen.typeIndex);
    vehicle.fuelType = fuelFromIndex(screen.fuelIndex);
    vehicle.odometerKm = odometer;
    vehicle.oilChangeIntervalKm = oilChange;
    vehicle.oilCheckIntervalKm = oilCheck;
    vehicle.filterIntervalKm = filter;

    if (screen.mode == VehicleMode::Add) {
        const int newId = addVehicle(state.db, vehicle);
        if (newId == -1) {
            setMessage(screen, true, "Not saved: every interval must be above 0.");
            return;
        }
        state.selectedVehicleId = newId;
        screen.mode = VehicleMode::View;
        setMessage(screen, false, "Vehicle added.");
    } else {
        const int index = findVehicleIndexById(state.db, editingId);
        if (index == -1) {
            setMessage(screen, true, "That vehicle no longer exists.");
            screen.mode = VehicleMode::View;
            return;
        }
        const int previousOdometer = state.db.vehicles[index].odometerKm;
        if (!editVehicle(state.db, editingId, vehicle)) {
            setMessage(screen, true, "Not saved: every interval must be above 0.");
            return;
        }
        screen.mode = VehicleMode::View;
        if (odometer < previousOdometer) {
            setMessage(screen, false, "Vehicle updated. The odometer stays at the higher value.");
        } else {
            setMessage(screen, false, "Vehicle updated.");
        }
    }
    screen.listNeedsSort = true;
}

// ----- drawing -----

// Left panel: "Add vehicle" button and the scrollable list of vehicles.
void drawVehicleList(GuiContext& state, VehicleScreenData& screen) {
    if (GuiButton(Rectangle{ LIST_X, 100.0f, LIST_WIDTH, 40.0f }, "+ Add vehicle")) {
        startAdd(state, screen);
    }

    const int count = state.db.vehicleCount;
    if (count == 0) {
        drawEmptyState(state, Rectangle{ LIST_X, LIST_TOP, LIST_WIDTH, 190.0f }, EmptyIcon::Vehicle,
                       "No vehicles yet", "Press Add vehicle to start.");
        return;
    }

    const float bottom = static_cast<float>(GetScreenHeight()) - 30.0f;
    const int visibleRows = static_cast<int>((bottom - LIST_TOP) / ROW_STEP);
    const Rectangle listArea{ LIST_X, LIST_TOP, LIST_WIDTH, bottom - LIST_TOP };

    if (CheckCollisionPointRec(GetMousePosition(), listArea)) {
        screen.listScroll -= static_cast<int>(GetMouseWheelMove());
    }
    const int maxScroll = (count > visibleRows) ? count - visibleRows : 0;
    if (screen.listScroll > maxScroll) screen.listScroll = maxScroll;
    if (screen.listScroll < 0) screen.listScroll = 0;

    // Left-aligned row text with room for the vehicle icon (restored after the loop).
    const int oldAlignment = GuiGetStyle(BUTTON, TEXT_ALIGNMENT);
    const int oldPadding = GuiGetStyle(BUTTON, TEXT_PADDING);
    GuiSetStyle(BUTTON, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);
    GuiSetStyle(BUTTON, TEXT_PADDING, 46);

    for (int row = 0; row < visibleRows && screen.listScroll + row < count; row++) {
        const Vehicle& vehicle = state.db.vehicles[screen.listScroll + row];
        const Rectangle rowBox{ LIST_X, LIST_TOP + row * ROW_STEP, LIST_WIDTH, 40.0f };

        char label[96];
        std::snprintf(label, sizeof(label), "%.50s  [%s]", vehicle.name.c_str(), vehicle.registration);
        if (GuiButton(rowBox, label)) {
            state.selectedVehicleId = vehicle.id;
            screen.mode = VehicleMode::View;
            screen.confirmRemove = false;
            setMessage(screen, false, "");
        }
        drawVehicleIcon(vehicle.type, rowBox.x + 10.0f, rowBox.y + 7.0f, 26.0f, Color{ 70, 95, 125, 255 });
        if (vehicle.id == state.selectedVehicleId) {
            DrawRectangleLinesEx(rowBox, 3.0f, DARKBLUE);   // highlight the selected row
        }
    }

    GuiSetStyle(BUTTON, TEXT_ALIGNMENT, oldAlignment);
    GuiSetStyle(BUTTON, TEXT_PADDING, oldPadding);
}

// Read-only details of the selected vehicle, with Edit and Remove buttons.
void drawDetails(GuiContext& state, VehicleScreenData& screen) {
    const int index = findVehicleIndexById(state.db, state.selectedVehicleId);
    if (index == -1) {
        drawUiText(state, "Select a vehicle from the list, or press + Add vehicle.",
                 static_cast<int>(RIGHT_X), 150, 20, GRAY);
        return;
    }
    const Vehicle& vehicle = state.db.vehicles[index];

    char line[160];
    const int x = static_cast<int>(RIGHT_X);
    int y = 150;

    std::snprintf(line, sizeof(line), "%.60s", vehicle.name.c_str());
    drawUiText(state, line, x, y, 26, DARKGRAY);
    y += 44;

    std::snprintf(line, sizeof(line), "Registration: %s", vehicle.registration);
    drawUiText(state, line, x, y, 20, DARKGRAY); y += 32;
    std::snprintf(line, sizeof(line), "Type: %s", typeLabel(vehicle.type));
    drawUiText(state, line, x, y, 20, DARKGRAY); y += 32;
    std::snprintf(line, sizeof(line), "Fuel: %s", fuelLabel(vehicle.fuelType));
    drawUiText(state, line, x, y, 20, DARKGRAY); y += 32;
    std::snprintf(line, sizeof(line), "Odometer: %d km", vehicle.odometerKm);
    drawUiText(state, line, x, y, 20, DARKGRAY); y += 32;
    std::snprintf(line, sizeof(line), "Oil change every %d km", vehicle.oilChangeIntervalKm);
    drawUiText(state, line, x, y, 20, DARKGRAY); y += 32;
    std::snprintf(line, sizeof(line), "Oil level check every %d km", vehicle.oilCheckIntervalKm);
    drawUiText(state, line, x, y, 20, DARKGRAY); y += 32;
    std::snprintf(line, sizeof(line), "Filter change every %d km", vehicle.filterIntervalKm);
    drawUiText(state, line, x, y, 20, DARKGRAY);

    if (GuiButton(Rectangle{ RIGHT_X, BUTTON_Y, 140.0f, 40.0f }, "Edit")) {
        startEdit(state, screen);
    }
    if (GuiButton(Rectangle{ RIGHT_X + 160.0f, BUTTON_Y, 140.0f, 40.0f }, "Remove")) {
        screen.confirmRemove = true;
    }
}

// Add / edit form: text boxes, the two choice groups, and Save / Cancel.
void drawForm(GuiContext& state, VehicleScreenData& screen) {
    updateFocus(screen);

    for (int field = 0; field < FieldCount; field++) {
        GuiLabel(Rectangle{ RIGHT_X, fieldY(field), LABEL_WIDTH, FIELD_HEIGHT }, fieldLabel(field));
        GuiTextBox(fieldBox(field), fieldText(screen, field), fieldSize(field),
                   screen.activeField == field);
    }

    GuiLabel(Rectangle{ RIGHT_X, 238.0f, LABEL_WIDTH, FIELD_HEIGHT }, "Type");
    // raygui gives EACH toggle the full width of the group, so the width here is one toggle.
    GuiToggleGroup(Rectangle{ FIELD_X, 238.0f, 146.0f, FIELD_HEIGHT },
                   "Motorcycle;Car", &screen.typeIndex);

    GuiLabel(Rectangle{ RIGHT_X, 282.0f, LABEL_WIDTH, FIELD_HEIGHT }, "Fuel");
    GuiToggleGroup(Rectangle{ FIELD_X, 282.0f, 72.0f, FIELD_HEIGHT },
                   "Petrol;Diesel;CNG;Hybrid", &screen.fuelIndex);

    if (GuiButton(Rectangle{ RIGHT_X, BUTTON_Y, 140.0f, 40.0f }, "Save")) {
        saveForm(state, screen);
    }
    if (GuiButton(Rectangle{ RIGHT_X + 160.0f, BUTTON_Y, 140.0f, 40.0f }, "Cancel")) {
        screen.mode = VehicleMode::View;
        setMessage(screen, false, "");
    }
}

// Shows the last result (success in green, problem in red) under the form or details.
void drawMessage(const GuiContext& state, const VehicleScreenData& screen) {
    if (screen.message[0] != '\0') {
        drawUiText(state, screen.message, static_cast<int>(RIGHT_X), static_cast<int>(MESSAGE_Y), 18,
                 screen.messageIsError ? RED : DARKGREEN);
    }
}

// Full-window confirmation before a vehicle is removed.
void drawRemoveConfirm(GuiContext& state, VehicleScreenData& screen) {
    const int index = findVehicleIndexById(state.db, state.selectedVehicleId);
    if (index == -1) {
        screen.confirmRemove = false;
        return;
    }

    const float width = static_cast<float>(GetScreenWidth());
    const float height = static_cast<float>(GetScreenHeight());
    DrawRectangle(0, 0, static_cast<int>(width), static_cast<int>(height), Color{0, 0, 0, 120});

    const Rectangle box{ width / 2.0f - 230.0f, height / 2.0f - 110.0f, 460.0f, 220.0f };
    DrawRectangleRec(box, RAYWHITE);
    DrawRectangleLinesEx(box, 2.0f, GRAY);

    char title[120];
    std::snprintf(title, sizeof(title), "Remove \"%.50s\"?", state.db.vehicles[index].name.c_str());
    drawUiText(state, title, static_cast<int>(box.x) + 20, static_cast<int>(box.y) + 22, 22, DARKGRAY);
    drawUiText(state, "Its fuel logs, service records and expenses", static_cast<int>(box.x) + 20,
             static_cast<int>(box.y) + 70, 18, GRAY);
    drawUiText(state, "will also be deleted. This cannot be undone.", static_cast<int>(box.x) + 20,
             static_cast<int>(box.y) + 94, 18, GRAY);

    if (GuiButton(Rectangle{ box.x + 20.0f, box.y + 150.0f, 200.0f, 44.0f }, "Yes, remove")) {
        if (removeVehicle(state.db, state.selectedVehicleId)) {
            state.selectedVehicleId = -1;
            screen.mode = VehicleMode::View;
            screen.listNeedsSort = true;
            setMessage(screen, false, "Vehicle removed.");
        } else {
            setMessage(screen, true, "Could not remove the vehicle.");
        }
        screen.confirmRemove = false;
    }
    if (GuiButton(Rectangle{ box.x + 240.0f, box.y + 150.0f, 200.0f, 44.0f }, "Cancel")) {
        screen.confirmRemove = false;
    }
}

} // namespace

// ----- entry point called by gui.cpp every frame -----

void drawVehicleScreen(GuiContext& state) {
    VehicleScreenData& screen = screenData<VehicleScreenData>(state.vehicleData);

    if (screen.listNeedsSort) {
        sortVehiclesByName(state.db);
        screen.listNeedsSort = false;
    }

    // While the remove confirmation is open, the controls behind it must not respond.
    const bool confirming = screen.confirmRemove;
    if (confirming) {
        GuiLock();
    }
    drawVehicleList(state, screen);
    if (screen.mode == VehicleMode::View) {
        drawDetails(state, screen);
    } else {
        drawForm(state, screen);
    }
    drawMessage(state, screen);
    if (confirming) {
        GuiUnlock();
    }

    if (screen.confirmRemove) {
        drawRemoveConfirm(state, screen);
    }
}
