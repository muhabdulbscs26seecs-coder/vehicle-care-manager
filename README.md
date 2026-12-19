<p align="center">
  <img src="docs/logo.png" alt="Vehicle Care Manager logo" width="140">
</p>

# Vehicle Care Manager

CS-110 Fundamentals of Programming, semester project, NUST SEECS, batch 2K26-BSCS-16.
Group Zero Friction.

A C++ application for several vehicles per user: it logs refuels and maintenance, calculates
average mileage and cost per km, shows weekly and monthly cost breakdowns, and warns at
start-up when an oil check, oil change or filter change is overdue by kilometres.
Console version first, then a raylib graphical interface on the same logic.

## Team and modules

| Member | Modules |
| --- | --- |
| Muhammad Abdullah | M1 Menu and input validation (`ui`), M4 Maintenance and alerts, shared `datetime_utils` |
| Aliyan Ahmed | M2 Vehicle manager (`vehicles`), M3 Mileage tracker (`fuel`) |
| Ch M. Arham Imran | M5 Cost analytics (`analytics`), M6 Storage and reports (`storage`) |

## Build and run

With g++ (MinGW on Windows is fine), from the project folder:

    g++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -o vcm
    ./vcm            (on Windows: vcm.exe)

With CMake (builds the console app `vcm` and the GUI app `vcm_gui`; the first configure
downloads Raylib and Raygui, so it needs internet and, on Linux, the OpenGL/X11 dev packages):

    cmake -S . -B build
    cmake --build build
    cmake --build build --target run_console     (or run_gui; starts in the project folder)

Console only, with no download: `cmake -S . -B build -DVCM_BUILD_GUI=OFF`.
Prerequisites and details: `docs/GUI_ARCHITECTURE.md`.

Try the sample data by copying the four files from `data/demo/` into `data/`.

## Folders

- `include/`  header files: the contract between modules
- `src/`      the code
- `data/`     saved data (only `data/demo/` is kept in Git)
- `docs/`     architecture, Git workflow, proposal, test log
- `tests/`    small test programs

Read `docs/ARCHITECTURE.md` and `docs/GIT_WORKFLOW.md` before writing code.
