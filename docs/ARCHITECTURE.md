# Architecture and conventions

This page is the group's agreement. Read it together, change what you disagree with,
then freeze it. After the freeze, `include/types.h` and all `include/*.h` files change
only through a Pull Request that the other two members approve.

## 1. Layers

```
  M1  ui.cpp  (console now, raylib GUI later)      <- the ONLY place with cin / cout
        |
  M2 vehicles   M3 fuel   M4 maintenance   M5 analytics        <- logic, no printing
        |
  M6  storage.cpp  (files)
```

Rules:

1. Only `ui.cpp` reads from the keyboard or prints. Logic functions take values and
   return values. This lets the GUI replace the console without touching M2 to M6.
2. No global variables. All data lives in one `Database` object passed by reference.
3. Every function that can fail returns `bool` (or -1 for "not found") instead of
   printing an error. The UI decides what to tell the user.
4. Validate in two places: `ui.cpp` re-asks the user, and the logic function checks again.
5. Units: distances in km (`int`), fuel in litres (`double`), money in Rs (`double`).

## 2. Naming conventions

| Thing | Style | Example |
| --- | --- | --- |
| Functions and variables | camelCase | `calcAverageMileage`, `odometerKm` |
| Structs | PascalCase | `Vehicle`, `FuelLog` |
| Constants | UPPER_SNAKE_CASE | `DUE_SOON_KM` |
| Enum values | UPPER_SNAKE with a prefix | `SERVICE_OIL_CHANGE` |
| Files | lowercase with underscores | `datetime_utils.cpp` |
| Counts of things | `xxxCount`; capacity is `xxxCapacity` | `vehicleCount` |
| Indexes | `xxxIndex` | `vehicleIndex` |
| Booleans | start with is / has | `isFullTank` |

Also: one statement per line, braces on every `if` and loop, 4 spaces of indentation, a
one-line comment above every function saying what it does. No `using namespace std;` in
headers.

## 3. Ownership

| Module | Files | Owner |
| --- | --- | --- |
| Date helpers (shared) | `datetime_utils` | Muhammad Abdullah |
| M1 Menu and validation | `ui`, `main` | Muhammad Abdullah |
| M4 Maintenance and alerts | `maintenance` | Muhammad Abdullah |
| M2 Vehicle manager | `vehicles` | Aliyan Ahmed |
| M3 Mileage tracker | `fuel` | Aliyan Ahmed |
| M5 Cost analytics | `analytics` | Ch M. Arham Imran |
| M6 Storage and reports | `storage` | Ch M. Arham Imran |

Edit only your own files. If you need a new function from someone else's module, ask them
(or add the prototype in a Pull Request). `ui.cpp` holds the screens of all modules: each
owner writes their own screen function inside it, in their own branch, so keep each
screen in its own function to avoid merge conflicts.

## 4. Data files (written and read by M6)

Folder `data/`. One record per line, fields separated by `|`, dates as `DD-MM-YYYY`,
enums saved as their integer value. Text fields must not contain `|` (the UI rejects it).

| File | Fields in order |
| --- | --- |
| `vehicles.txt` | id, name, registration, type, fuelType, odometerKm, oilChangeIntervalKm, oilCheckIntervalKm, filterIntervalKm |
| `fuel_logs.txt` | vehicleId, date, odometerKm, litres, pricePerLitre, isFullTank (1 or 0) |
| `service_records.txt` | vehicleId, date, odometerKm, serviceType, cost, notes |
| `expenses.txt` | vehicleId, date, category, amount, description |

Examples are in `data/demo/`. The interval numbers there are illustrative: use the values
from your own vehicle's manual.

## 5. Build order (each step needs the one before)

1. `datetime_utils` (Muhammad) and `initDatabase`, `freeDatabase`, the four `grow...`
   functions (Aliyan). Everything else depends on these. Write a small test for each.
2. `ui` input helpers (`readIntInRange` and friends) and the main menu loop.
3. `addVehicle` and the vehicle screen; `saveDatabase` / `loadDatabase` so data survives.
4. `addFuelLog` and mileage; `addServiceRecord`, `kmUntilDue`, `buildAlerts`.
5. Analytics: cost matrix, period comparison.
6. Report export, input-validation sweep, test log, README.
7. GUI (raylib) over the same functions.

## 6. Where every course topic is used

| Topic | Where |
| --- | --- |
| Variables, I/O, operators, modulo | everywhere; `weekdayOf` (modulo 7) |
| if / else / switch / ternary | `runMainLoop` (switch), `getAlertLevel`, `intervalFor` |
| Loops, nested loops, break, continue | menu loop, `buildAlerts`, `buildCostMatrix` |
| Functions, by value and by reference | all modules; `Database&` and `double&` outputs |
| 1-D arrays, sorting, searching | `sortFuelLogsByDate`, `sortVehiclesByName`, `findVehicleIndexById` |
| Recursion | `findFuelLogByDate` (binary search), `sumRecursive` |
| 2-D arrays | `buildCostMatrix` (period x category) |
| Character arrays and strings | `registration[]`, `isValidRegistration`, `splitFields`, `parseDate` |
| Enums | `VehicleType`, `ServiceType`, `ExpenseCategory`, `AlertLevel`, `PeriodType` |
| Pointers, dynamic memory | `Database` arrays, `grow...`, `freeDatabase` |
| Structs | `Vehicle`, `FuelLog`, `ServiceRecord`, `Expense`, `Alert`, `Database` |
| File handling | M6 `save` / `load` / `exportSummaryReport` |

## 7. Decisions to confirm in the group meeting

Write the answers here before coding:

- [ ] Date format DD-MM-YYYY and the valid year range: ______
- [ ] Default intervals offered when adding a vehicle (oil change / oil check / filter): ______
- [ ] `DUE_SOON_KM` (currently 200): ______
- [ ] When a vehicle is removed, are its logs deleted too? ______
- [ ] Maximum vehicles, or unlimited because the arrays grow? ______
- [ ] Is "oil level check" recorded with cost 0 unless oil was topped up? ______
- [ ] Is the program run from the project folder (so `data/` is found)? ______

## 8. GUI plan (raylib)

Phase Three adds `gui/main_gui.cpp`. It calls the same functions from `vehicles`, `fuel`,
`maintenance`, `analytics` and `storage`, and draws the screens with raylib and raygui:
a start-up alert banner, a vehicle list, entry forms, and bar charts for weekly and
monthly costs. Because the logic never prints, nothing in M2 to M6 changes.
