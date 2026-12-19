# Vehicle Care Manager — GUI Architecture (Raylib + Raygui)

Status: **Scaffold for team review**. This document is a starting agreement, not a
replacement for the frozen console/business-logic architecture. Confirm exact APIs
against the current `include/*.h` files before implementing screens.

## 1. Goals

- Add a graphical application using Raylib and Raygui.
- Preserve the existing console application.
- Reuse the existing business logic and data model.
- Keep GUI code separate from business logic and storage.
- Allow three developers to work in separate files and branches.

## 2. Proposed folder layout

```text
src/                 Existing business logic: vehicles, fuel, maintenance,
                     analytics, storage, datetime_utils. Keep shared logic here.
console/             Existing console entry point and console UI (move only after
                     updating CMake and checking all paths).
gui/                 New Raylib/Raygui application and screen files.
include/             Existing business headers and types; add GUI headers only
                     when an agreed interface requires them.
data/                Existing application data.
tests/               Existing tests.
docs/                Architecture and workflow documentation.
```

Do not move the existing `main.cpp` and `ui.cpp` until the team has a tested
CMake change. A safer transition is to first create `console/`, move the files,
then update the console target and build it before adding the GUI target.

## 3. Build targets

The intended CMake design is two independent executables:

- `vcm_console`: existing console entry point + existing console UI + shared `src/`.
- `vcm_gui`: `gui/gui_main.cpp` + GUI screen files + shared `src/` + Raylib + Raygui.

Both executables must link the shared business-logic sources. They must not both
compile two different `main()` functions into one executable.

Use one CMake target per application. Keep the C++ standard consistent with the
existing project (C++17 is recommended if the code uses `std::filesystem`).
Pin/document the Raylib and Raygui versions and use the same dependency method
on all three computers. Do not commit machine-specific absolute paths.

## 4. GUI responsibilities

- `gui_main.cpp`: create window, set frame rate, initialize app state, run event/draw
  loop, save/free database on shutdown after wiring the real storage API.
- `gui.h`: shared GUI declarations and small GUI state types only.
- `gui.cpp`: common window shell, navigation, shared style, screen dispatch.
- `dashboard.cpp`: dashboard cards and start-up maintenance alerts.
- `vehicle_screen.cpp`: vehicle list, add/edit/remove/select.
- `fuel_screen.cpp`: refuelling entry, fuel history, mileage and fuel-cost display.
- `maintenance_screen.cpp`: service history and maintenance due/overdue information.
- `analytics_screen.cpp`: weekly/monthly category summaries and comparisons/charts.
- `reports_screen.cpp`: report export through the existing storage API.

Screen functions should draw UI and translate user actions into calls to the existing
business modules. They should not duplicate calculations or directly manipulate
dynamic arrays unless the existing API explicitly requires it.

## 5. Ownership and branch workflow

| Developer | Branch | Files |
| --- | --- | --- |
| Abdullah | `feature/gui-abdullah` | `gui_main.cpp`, `gui.cpp`, `gui.h`, `dashboard.cpp`, CMake integration |
| Aliyan | `feature/gui-aliyan` | `vehicle_screen.cpp`, `fuel_screen.cpp` |
| Arham | `feature/gui-arham` | `maintenance_screen.cpp`, `analytics_screen.cpp`, `reports_screen.cpp` |

All three branches should be created from `feature/gui`, not `main`.

Each developer commits and pushes only their own branch. Each PR targets
`feature/gui`. The integration lead reviews and merges the PRs. Avoid editing the
same files in parallel. Changes to `gui.h`, shared state, CMake, or shared styles
must be coordinated first.

## 6. Shared data and lifecycle

The GUI should use the same `Database` type and the existing module functions.
Before implementation, inspect `include/types.h`, `include/storage.h`,
`include/vehicles.h`, `include/fuel.h`, `include/maintenance.h`, and
`include/analytics.h`.

The integration lead must decide how the `Database` is owned and passed to screens.
Prefer one application-level state object that owns or references the database,
rather than globals. Ensure startup loads data once and shutdown saves and frees
it once. Never let each screen independently load or free the database.

The scaffold `GuiState` intentionally does not guess the project's `Database`
members or function signatures. Update it after reviewing the actual headers.

## 7. Input and UI conventions

- Validate dates, positive numbers, IDs and odometer constraints through existing
  logic functions and shared validation helpers.
- Show clear success/error messages in the GUI; business modules should not print.
- Confirm vehicle deletion and other destructive actions.
- Avoid blocking console input (`cin`) in GUI code.
- Keep UI functions responsive; do not perform long file operations every frame.
- Use consistent spacing, typography, colours and button labels.
- Do not store pointers to temporary strings or temporary data.

## 8. Dependency and build rules

- Agree one Raylib version and one Raygui version for all developers.
- Prefer a reproducible CMake dependency setup or documented package installation.
- Do not commit `build/`, compiler binaries, generated object files, or machine-local
  absolute paths.
- Use a clean configure/build after changing compiler or dependency configuration.
- Test both `vcm_console` and `vcm_gui` targets after CMake integration.
- Keep `CMakeLists.txt` changes on the integration branch and review them carefully.

## 9. Integration checklist

- [ ] Existing console target still builds and runs.
- [ ] GUI target configures and links Raylib/Raygui.
- [ ] GUI loads the database once at startup.
- [ ] Navigation opens every screen.
- [ ] Screens call existing business logic.
- [ ] Add/edit/delete actions validate and report outcomes.
- [ ] Maintenance alerts match console/business-logic results.
- [ ] Analytics match existing calculations.
- [ ] Data persists after closing and reopening either application.
- [ ] Report export works.
- [ ] No duplicate `main()` or duplicate business logic.
- [ ] Clean build succeeds on all three developers' computers.
