# Vehicle Care Manager — GUI Architecture (Raylib + Raygui)

Status: **Integrated scaffold (v1)**. Build system, shared GUI state, database lifecycle
and screen interfaces are in place. The six screens are still stubs for their owners.
This page does not replace the frozen console/business-logic architecture in
`docs/ARCHITECTURE.md`; `include/*.h` and `src/*` were **not** changed.

## 1. Goals

- Add a graphical application using Raylib and Raygui.
- Preserve the existing console application (executable is still called `vcm`).
- Reuse the existing business logic and data model; no duplicated algorithms.
- Keep GUI code separate from business logic and storage.
- Let three developers work in separate files and branches.

## 2. Folder layout

```text
include/    Existing business headers and types (unchanged).
src/        Business logic (vehicles, fuel, maintenance, analytics, storage,
            datetime_utils)  +  console-only main.cpp and ui.cpp.
gui/        Raylib/Raygui application: shell + one file per screen.
cmake/      GuiDependencies.cmake - pinned Raylib / Raygui download.
data/       Saved data. Same folder for both applications.
docs/       Documentation.
```

Nothing was moved. `src/main.cpp` and `src/ui.cpp` stay where they are; CMake simply
leaves those two files out of the shared library.

## 3. Build targets

| Target | What it is | Output |
| --- | --- | --- |
| `vcm_core` | static library: every `src/*.cpp` **except** `main.cpp` and `ui.cpp` | — |
| `vcm_console` | `src/main.cpp` + `src/ui.cpp` + `vcm_core` | `vcm` (`vcm.exe`) |
| `vcm_gui` | every `gui/*.cpp` + `vcm_core` + Raylib + Raygui | `vcm_gui` (`vcm_gui.exe`) |

Both applications link the same `vcm_core`, so the business logic is compiled once and
used by both. There is exactly one `main()` per executable. New files in `src/` (shared
logic) and `gui/` (screens) are picked up automatically; re-run the build, no CMake edit.

### Dependencies (reproducible)

`cmake/GuiDependencies.cmake` downloads fixed release tarballs and checks a SHA256 hash:

| Library | Version |
| --- | --- |
| Raylib | 5.5 |
| Raygui | 4.0 |

Nothing is installed system-wide and no absolute paths are used. To upgrade, change the
version **and** hash in that one file, in a PR that all three members build. (Raylib 6.2 +
Raygui 5.0 compile and link with this project but were not run-tested, so we stay on 5.5 / 4.0.)

### Prerequisites

- A C++17 compiler and **CMake 3.18 or newer**.
- Internet access on the first configure (to download Raylib and Raygui).
- Linux (Debian/Ubuntu) also needs the X11/OpenGL development packages:

      sudo apt install build-essential cmake libgl1-mesa-dev libx11-dev libxrandr-dev \
                       libxinerama-dev libxcursor-dev libxi-dev

- Windows: MinGW-w64 or Visual Studio. macOS: Xcode command line tools.
  (Linux was tested; Windows and macOS need no extra libraries but have not been tested yet.)

### Build and run

    cmake -S . -B build                 # both applications
    cmake --build build                 # add -j4 to go faster

    cmake --build build --target vcm_console     # console only
    cmake --build build --target vcm_gui         # GUI only

    cmake --build build --target run_console     # run from the project root
    cmake --build build --target run_gui

Console only (no download, no OpenGL libraries needed):

    cmake -S . -B build -DVCM_BUILD_GUI=OFF

Windows MinGW example: `cmake -S . -B build -G "MinGW Makefiles"`.
Offline machine: unpack the two tarballs once and pass
`-DFETCHCONTENT_SOURCE_DIR_RAYLIB=<folder>` and `-DFETCHCONTENT_SOURCE_DIR_RAYGUI=<folder>`.
Use a fresh `build/` folder after changing compiler or dependency settings, and never commit it.

### Run from the project root

The data folder is the relative path `DATA_FOLDER` (`"data/"`, `include/types.h`). Both
programs must therefore start in the project root to see the same files. The `run_*`
targets and the Visual Studio debugger do this automatically; in other IDEs set the
working directory to the project root. Running from `build/` would read and write
`build/data/` instead.

## 4. Final GUI interfaces (`gui/gui.h`)

```cpp
enum class GuiScreen { Dashboard, Vehicles, Fuel, Maintenance, Analytics, Reports };

using ScreenData = std::shared_ptr<void>;

struct GuiContext {                 // created once in gui_main.cpp, never copied
    explicit GuiContext(Database& database);
    Database& db;                   // the one Database (owned by main)
    bool databaseLoadedOk = true;   // false: a data file existed but could not be read
    int  skippedLines     = 0;      // damaged lines skipped at load (console prints this too)
    GuiScreen currentScreen = GuiScreen::Dashboard;
    int  selectedVehicleId  = -1;   // a Vehicle::id, or -1
    bool showExitConfirmation = false;
    ScreenData dashboardData, vehicleData, fuelData,
               maintenanceData, analyticsData, reportsData;   // one private slot per screen
};

template <typename T> T& screenData(ScreenData& slot);        // get/create private state

void initializeGui(GuiContext& state);   // after InitWindow()
void drawGui(GuiContext& state);         // sidebar + dispatch to the active screen
void shutdownGui(GuiContext& state);     // before CloseWindow()

void drawDashboardScreen(GuiContext& state);     // Abdullah
void drawVehicleScreen(GuiContext& state);       // Aliyan
void drawFuelScreen(GuiContext& state);          // Aliyan
void drawMaintenanceScreen(GuiContext& state);   // Arham
void drawAnalyticsScreen(GuiContext& state);     // Arham
void drawReportsScreen(GuiContext& state);       // Arham
```

Changes from the first scaffold, and why:

- **`GuiState` is now `GuiContext`.** `raygui.h` defines its own `enum GuiState`, so the
  two could not be included in the same file (the build failed in `gui.cpp`).
- **Sidebar navigation fixed.** Raygui 4.0's `GuiListView` always returns 0 and reports
  the selection only through its `active` argument; the old `if (GuiListView(...))` never
  fired. `gui.cpp` now reads `active` and ignores the `-1` produced by clicking the
  selected row.
- **`gui/raygui_impl.cpp` added.** `raygui.h` is a single-header library; exactly one
  `.cpp` defines `RAYGUI_IMPLEMENTATION`. Other files only `#include "raygui.h"`.
- Screen function names and the "one file per screen" layout are unchanged.

### Screen-private state (no globals, no shared edits)

Each screen keeps its own form text, scroll positions and messages in a struct declared
**inside its own `.cpp`**, stored in its own slot of `GuiContext`:

```cpp
namespace { struct VehicleScreenData { char nameBuffer[64] = ""; bool editing = false; }; }

void drawVehicleScreen(GuiContext& state) {
    VehicleScreenData& screen = screenData<VehicleScreenData>(state.vehicleData);
    ...
}
```

Rules: use only your own slot, always with the same type; the struct may own Raylib
resources because `shutdownGui` destroys it before `CloseWindow()`. Because nobody adds
fields to `gui.h`, screen branches do not conflict.

## 5. Database lifecycle (`gui/gui_main.cpp`)

```text
initDatabase(db)  ->  loadDatabase(db, DATA_FOLDER, skippedLines)
  -> InitWindow -> GuiContext state(db) -> initializeGui -> frame loop (drawGui)
  -> shutdownGui -> CloseWindow -> saveDatabase(db, DATA_FOLDER) -> freeDatabase(db)
```

- It happens **once, in `main()`**, mirroring `src/main.cpp`. Screens never call
  `initDatabase`, `loadDatabase` or `freeDatabase`. Saving happens once at exit; agree
  as a team before adding extra `saveDatabase` calls.
- `db` is owned by `main()`; `GuiContext` only holds a reference. Never copy a `Database`
  (it holds raw pointers; a copy would double-free).
- If `loadDatabase` returns `false` (a data file exists but cannot be read) the GUI does
  **not** save on exit, so unreadable data is never replaced by an empty database. The exit
  code is 1 and the Dashboard can read `state.databaseLoadedOk`.
- Damaged lines are skipped on load (`state.skippedLines`) and are dropped by the next
  save, same as the console. The Dashboard owner should show a notice when it is > 0.
- A failed `saveDatabase` at exit is currently reported with `TraceLog` and exit code 1
  only (the window is already closed). A "save failed" dialog is a possible later
  improvement in the shell.
- Do not keep pointers into `state.db.vehicles` (etc.) between frames: `addVehicle`,
  `removeVehicle` and `grow*` can move or shift records. Keep `selectedVehicleId`, and look
  up the index each frame with `findVehicleIndexById`. After `removeVehicle`, reset
  `selectedVehicleId` to -1 if it was the removed id.

## 6. Existing API used by screens (do not re-implement)

All take `state.db`. They are the real signatures from `include/`.

| Module | Functions |
| --- | --- |
| `vehicles.h` | `addVehicle(db, const Vehicle&)` → id or -1; `editVehicle(db, id, const Vehicle&)`; `removeVehicle(db, id)`; `findVehicleIndexById(db, id)`; `findVehicleIndexByRegistration(db, reg)`; `sortVehiclesByName(db)`; `isValidRegistration(reg)`; `updateOdometer(db, id, km)` |
| `fuel.h` | `addFuelLog(db, const FuelLog&)`; `sortFuelLogsByDate(db)`; `calcAverageMileage(db, id, double&)`; `calcFuelCostPerKm(db, id, double&)`; `fuelLogCost(log)` |
| `maintenance.h` | `addServiceRecord(db, const ServiceRecord&)`; `buildAlerts(db, Alert[], MAX_ALERTS)`; `kmUntilDue(db, vehicle, type)`; `getAlertLevel(km)`; `lastServiceOdometer`; `lastServiceDate`; `intervalFor`; `serviceTypeName(type)` |
| `analytics.h` | `periodStart/periodEnd(today, PeriodType, periodsBack)`; `totalForCategory(...)`; `buildCostMatrix(db, id, type, today, periodCount, matrix[MAX_PERIODS][EXPENSE_CATEGORY_COUNT])`; `rowTotal`; `percentChange`; `categoryName(category)` |
| `storage.h` | `exportSummaryReport(db, vehicleId, filePath)` (Reports screen) |
| `datetime_utils.h` | `getTodayDate()`; `isValidDate`; `parseDate(text, Date&)`; `dateToString(date)`; `compareDates`; `daysBetween`; `addDays` |

`ui.h` is console-only and is **not** linked into the GUI. Notes for form code:
`Vehicle::registration` is a `char[MAX_REG_LEN]` (use a buffer of at most that size);
`name`, `notes` and `description` must not contain `|`; the logic functions re-validate
and return `false`/`-1`, and the screen shows that as a message (they never print).

## 7. Responsibilities and ownership

| File | Responsibility | Owner |
| --- | --- | --- |
| `gui_main.cpp` | window, database lifecycle, frame loop | Abdullah |
| `gui.h`, `gui.cpp`, `raygui_impl.cpp` | shared types, shell, navigation, style | Abdullah |
| `dashboard.cpp` | summary cards, start-up alerts, load/skip notice | Abdullah |
| `vehicle_screen.cpp` | list, select, add/edit/remove | Aliyan |
| `fuel_screen.cpp` | refuel form, history, mileage and cost | Aliyan |
| `maintenance_screen.cpp` | service history, due/overdue, add service | Arham |
| `analytics_screen.cpp` | weekly/monthly summaries and charts | Arham |
| `reports_screen.cpp` | export through `exportSummaryReport`, show status | Arham |
| `CMakeLists.txt`, `cmake/` | build | Abdullah |

| Developer | Branch |
| --- | --- |
| Abdullah | `feature/gui-abdullah` |
| Aliyan | `feature/gui-aliyan` |
| Arham | `feature/gui-arham` |

All three branches start from `feature/gui`, and each PR targets `feature/gui`. Changes to
`gui.h`, `GuiContext`, CMake or shared styling are coordinated first.

## 8. Input and UI conventions

- Validate through the existing logic functions; show clear success/error messages in the GUI.
- Confirm vehicle deletion and other destructive actions.
- No `cin`/`cout` in GUI code. No file I/O inside the per-frame draw path except in
  response to a button press.
- Raygui text boxes need `char` buffers that outlive the frame (keep them in your screen
  data struct, never as pointers to temporaries).
- Consistent spacing, typography, colours and button labels (shared style lives in `gui.cpp`).
- Raygui and Raylib names such as `GuiState`, `Rectangle`, `Color`, `Font` are taken;
  avoid reusing them for your own types.

## 9. Integration checklist

Verified on Ubuntu 24.04 (g++ 13.3, CMake 4.5.1), including an AddressSanitizer +
UndefinedBehaviorSanitizer build and a run under a virtual display:

- [x] Existing console target still builds and runs (no warnings; same `vcm` executable).
- [x] GUI target configures and links Raylib/Raygui from pinned, hash-checked sources.
- [x] Console-only configuration works with no download (`-DVCM_BUILD_GUI=OFF`).
- [x] GUI loads the database once at start-up and saves/frees it once at exit (no leaks, no UB).
- [x] A failed load does not overwrite data on exit.
- [x] Navigation opens every screen stub.
- [x] No duplicate `main()`; no business logic duplicated or modified.

To do as screens are written (everyone):

- [ ] Screens call existing business logic and report add/edit/delete outcomes.
- [ ] Maintenance alerts match the console's.
- [ ] Analytics match the existing calculations.
- [ ] Data persists after closing and reopening either application.
- [ ] Report export works.
- [ ] Clean build succeeds on all three developers' computers (including Windows/macOS).
