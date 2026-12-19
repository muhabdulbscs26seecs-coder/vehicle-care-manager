// reports_screen.cpp - Export summary reports (text files) for one or all vehicles.
// Owner: Arham Imran (per docs/GUI_ARCHITECTURE.md). The report itself is written by
// exportSummaryReport() in src/storage.cpp; this file only chooses the file name, calls it,
// and shows the result. It does not write a second report implementation.

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

#include "gui.h"
#include "raygui.h"     // no RAYGUI_IMPLEMENTATION here: gui/raygui_impl.cpp provides it
#include "storage.h"
#include "vehicles.h"

namespace {

// ----- layout (pixels) -----
const float LIST_X       = 260.0f;     // left panel: vehicle choice (same as the other screens)
const float LIST_WIDTH   = 260.0f;
const float LIST_TOP     = 140.0f;
const float LIST_STEP    = 40.0f;
const float RIGHT_X      = 540.0f;     // right panel: export buttons, status and preview
const float PREVIEW_TOP  = 334.0f;
const float PREVIEW_STEP = 17.0f;

const char* REPORT_FOLDER = "reports";
const int   PREVIEW_MAX_LINES = 26;
const int   PREVIEW_LINE_SIZE = 128;

// Everything this screen remembers between frames. Lives in state.reportsData.
struct ReportsScreenData {
    bool initialised = false;
    int  listScroll = 0;
    bool messageIsError = false;
    char message[200] = "";
    char savedPath[200] = "";           // path of the file written by the last export
    int  previewVehicleId = -1;         // which vehicle the preview below belongs to
    int  previewLineCount = 0;
    char previewLines[PREVIEW_MAX_LINES][PREVIEW_LINE_SIZE] = {};
};

// ----- helpers -----

void setMessage(ReportsScreenData& screen, bool isError, const char* text) {
    screen.messageIsError = isError;
    std::snprintf(screen.message, sizeof(screen.message), "%s", text);
}

// One file per vehicle. The registration holds only letters, digits and '-', so it is a safe file name.
std::string reportPathFor(const Vehicle& vehicle) {
    return std::string(REPORT_FOLDER) + "/report_" + vehicle.registration + ".txt";
}

// Creates the reports folder if needed. Called only when a button is pressed.
bool ensureReportFolder() {
    std::error_code error;
    std::filesystem::create_directories(REPORT_FOLDER, error);
    return !error;
}

// Reads the first lines of a saved report, so the user can see what was written.
void loadPreview(ReportsScreenData& screen, const std::string& path, int vehicleId) {
    screen.previewVehicleId = vehicleId;
    screen.previewLineCount = 0;
    std::ifstream in(path);
    std::string line;
    while (screen.previewLineCount < PREVIEW_MAX_LINES && std::getline(in, line)) {
        std::snprintf(screen.previewLines[screen.previewLineCount], PREVIEW_LINE_SIZE, "%s", line.c_str());
        screen.previewLineCount++;
    }
}

// Exports the selected vehicle. The storage layer writes the file, and this screen shows the outcome.
void exportSelected(GuiContext& state, ReportsScreenData& screen) {
    const int index = findVehicleIndexById(state.db, state.selectedVehicleId);
    if (index == -1) {
        setMessage(screen, true, "Select a vehicle on the left first.");
        return;
    }
    const Vehicle& vehicle = state.db.vehicles[index];
    if (!ensureReportFolder()) {
        setMessage(screen, true, "Could not create the 'reports' folder. Check the folder permissions.");
        return;
    }

    const std::string path = reportPathFor(vehicle);
    if (!exportSummaryReport(state.db, vehicle.id, path)) {
        setMessage(screen, true, "Could not write the report file. Is it open in another program?");
        return;
    }

    std::snprintf(screen.savedPath, sizeof(screen.savedPath), "%s", path.c_str());
    loadPreview(screen, path, vehicle.id);
    setMessage(screen, false, "Report saved.");
}

// Exports every vehicle, one file each, and reports how many succeeded.
void exportAll(GuiContext& state, ReportsScreenData& screen) {
    if (state.db.vehicleCount == 0) {
        setMessage(screen, true, "There are no vehicles to report on.");
        return;
    }
    if (!ensureReportFolder()) {
        setMessage(screen, true, "Could not create the 'reports' folder. Check the folder permissions.");
        return;
    }

    int saved = 0;
    for (int i = 0; i < state.db.vehicleCount; i++) {
        const Vehicle& vehicle = state.db.vehicles[i];
        if (exportSummaryReport(state.db, vehicle.id, reportPathFor(vehicle))) {
            saved++;
        }
    }

    char text[200];
    std::snprintf(text, sizeof(text), "Saved %d of %d reports in the '%s' folder.",
                  saved, state.db.vehicleCount, REPORT_FOLDER);
    setMessage(screen, saved < state.db.vehicleCount, text);
    screen.previewVehicleId = -1;       // the preview shows one vehicle, so clear it
    screen.savedPath[0] = '\0';
}

// ----- drawing -----

// Left panel: the vehicles. Clicking one selects it for the whole application.
void drawVehicleChoice(GuiContext& state, ReportsScreenData& screen) {
    drawUiText(state, "Vehicle", static_cast<int>(LIST_X), 100, 22, DARKGRAY);

    const int count = state.db.vehicleCount;
    if (count == 0) {
        drawUiText(state, "No vehicles yet.", static_cast<int>(LIST_X), static_cast<int>(LIST_TOP), 18, GRAY);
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

// Export buttons, the status line and where the file was saved.
void drawExportControls(GuiContext& state, ReportsScreenData& screen) {
    drawUiText(state, "Summary report", static_cast<int>(RIGHT_X), 100, 22, DARKGRAY);
    drawUiText(state, "Odometer, mileage, costs by week and month, and maintenance alerts.",
             static_cast<int>(RIGHT_X), 136, 18, GRAY);

    if (GuiButton(Rectangle{ RIGHT_X, 180.0f, 260.0f, 40.0f }, "Export selected vehicle")) {
        exportSelected(state, screen);
    }
    if (GuiButton(Rectangle{ RIGHT_X + 280.0f, 180.0f, 240.0f, 40.0f }, "Export all vehicles")) {
        exportAll(state, screen);
    }

    if (screen.message[0] != '\0') {
        drawUiText(state, screen.message, static_cast<int>(RIGHT_X), 236, 18,
                 screen.messageIsError ? RED : DARKGREEN);
    }
    if (screen.savedPath[0] != '\0') {
        drawUiText(state, TextFormat("Saved to: %s", screen.savedPath), static_cast<int>(RIGHT_X), 262, 16, GRAY);
    }
}

// Shows the lines of the last report written for the selected vehicle.
void drawPreview(const GuiContext& state, const ReportsScreenData& screen) {
    drawUiText(state, "Preview of the last report", static_cast<int>(RIGHT_X), 298, 20, DARKGRAY);

    const Rectangle box{ RIGHT_X, PREVIEW_TOP - 8.0f, 660.0f, 456.0f };
    DrawRectangleRec(box, WHITE);
    DrawRectangleLinesEx(box, 1.0f, LIGHTGRAY);

    if (screen.previewVehicleId != state.selectedVehicleId || screen.previewLineCount == 0) {
        drawUiText(state, "Export this vehicle to see its report here.", static_cast<int>(RIGHT_X) + 12,
                 static_cast<int>(PREVIEW_TOP) + 4, 16, GRAY);
        return;
    }
    for (int line = 0; line < screen.previewLineCount; line++) {
        char text[PREVIEW_LINE_SIZE];
        std::snprintf(text, sizeof(text), "%.90s", screen.previewLines[line]);
        drawUiText(state, text, static_cast<int>(RIGHT_X) + 12,
                 static_cast<int>(PREVIEW_TOP + line * PREVIEW_STEP), 14, DARKGRAY);
    }
}

} // namespace

// ----- entry point called by gui.cpp every frame -----

void drawReportsScreen(GuiContext& state) {
    ReportsScreenData& screen = screenData<ReportsScreenData>(state.reportsData);
    if (!screen.initialised) {
        sortVehiclesByName(state.db);
        screen.initialised = true;
    }

    drawVehicleChoice(state, screen);
    drawExportControls(state, screen);
    drawPreview(state, screen);
}
