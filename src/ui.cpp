// ui.cpp - M1. Owner: Muhammad Abdullah. The only file that uses cin / cout.
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include "ui.h"
#include "analytics.h"
#include "datetime_utils.h"
#include "fuel.h"
#include "maintenance.h"
#include "vehicles.h"

// ---------------------------------------------------------------
// Constants used only inside this file
// ---------------------------------------------------------------
const int MAX_NUMBER_LEN = 15;   // longest number text accepted (stops overflow)
const int MAX_TEXT_LEN   = 60;   // longest text accepted by readNonEmptyLine
const int UI_WIDTH       = 56;   // width of the banner and separator lines

const int MAX_ODOMETER_KM = 9999999;    // largest odometer reading accepted
const int MAX_INTERVAL_KM = 100000;     // largest service interval accepted

// Default service intervals offered when adding a vehicle (agreed in ARCHITECTURE.md).
const int DEFAULT_OIL_CHANGE_KM = 3000;
const int DEFAULT_OIL_CHECK_KM  = 500;
const int DEFAULT_FILTER_KM     = 6000;

// Main menu choices. 0 is Exit on purpose: readIntInRange returns its minimum value when
// the keyboard input ends, so the menu loop then stops instead of repeating forever.
// The same idea is used for "Back" in every sub-menu.
enum MenuChoice { MENU_EXIT, MENU_VEHICLES, MENU_REFUEL, MENU_MAINTENANCE, MENU_ANALYTICS };

enum VehicleMenuChoice     { VMENU_BACK, VMENU_LIST, VMENU_ADD, VMENU_EDIT, VMENU_REMOVE };
enum FuelMenuChoice        { FMENU_BACK, FMENU_ADD, FMENU_MILEAGE, FMENU_HISTORY };
enum MaintenanceMenuChoice { MMENU_BACK, MMENU_RECORD, MMENU_STATUS, MMENU_HISTORY };
enum AnalyticsMenuChoice   { AMENU_BACK, AMENU_MILEAGE, AMENU_WEEKLY, AMENU_MONTHLY };

// ---------------------------------------------------------------
// Part 1: validated input helpers (every helper re-asks until the input is valid)
// ---------------------------------------------------------------

// Returns the text without spaces, tabs and line endings at both ends.
static std::string trimText(const std::string& text) {
    const std::string whitespace = " \t\r\n";
    std::size_t first = text.find_first_not_of(whitespace);

    if (first == std::string::npos) {
        return "";
    }

    std::size_t last = text.find_last_not_of(whitespace);
    return text.substr(first, last - first + 1);
}

// Prints the prompt and reads one whole line from the keyboard.
// Returns false when the input has ended (Ctrl+D / Ctrl+Z or a closed pipe), so that
// no input helper can loop forever.
static bool readLine(const std::string& prompt, std::string& line) {
    std::cout << prompt;

    if (!std::getline(std::cin, line)) {
        std::cout << "\n";
        return false;
    }

    return true;
}

// Converts text such as "42", "-7" or "+3" into an int, checking every character.
// Returns false (and leaves result unchanged) for empty text, letters, decimals or a value
// that does not fit in an int.
static bool parseInteger(const std::string& text, int& result) {
    if (text.empty() || text.size() > static_cast<std::size_t>(MAX_NUMBER_LEN)) {
        return false;
    }

    std::size_t start = 0;
    bool isNegative = false;

    if (text[0] == '-') {
        isNegative = true;
        start = 1;
    } else if (text[0] == '+') {
        start = 1;
    }

    if (start == text.size()) {
        return false;       // only a sign, no digits
    }

    long long value = 0;
    for (std::size_t i = start; i < text.size(); i++) {
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
        value = value * 10 + (text[i] - '0');
        if (value > 2147483647LL) {
            return false;   // too big for an int
        }
    }

    result = static_cast<int>(isNegative ? -value : value);
    return true;
}

// Asks until the user types a whole number from minValue to maxValue (inclusive).
// If the input ends, it returns minValue so that the caller can stop safely.
int readIntInRange(const std::string& prompt, int minValue, int maxValue) {
    if (minValue > maxValue) {
        return minValue;    // no valid answer exists
    }

    std::string line;
    int value = minValue;
    bool isValid = false;

    do {
        if (!readLine(prompt, line)) {
            return minValue;
        }

        if (!parseInteger(trimText(line), value)) {
            std::cout << "  Invalid input: please enter a whole number.\n";
        } else if (value < minValue || value > maxValue) {
            std::cout << "  Please enter a number from " << minValue
                      << " to " << maxValue << ".\n";
        } else {
            isValid = true;
        }
    } while (!isValid);

    return value;
}

// Converts text such as "12", "12.5" or ".5" into a double. Only digits and one decimal
// point are allowed (no sign, no exponent, no commas). Returns false for anything else.
static bool parseDecimal(const std::string& text, double& result) {
    if (text.empty() || text.size() > static_cast<std::size_t>(MAX_NUMBER_LEN)) {
        return false;
    }

    int digitCount = 0;
    int dotCount = 0;

    for (std::size_t i = 0; i < text.size(); i++) {
        if (text[i] >= '0' && text[i] <= '9') {
            digitCount++;
        } else if (text[i] == '.') {
            dotCount++;
        } else {
            return false;
        }
    }

    if (digitCount == 0 || dotCount > 1) {
        return false;
    }

    result = std::strtod(text.c_str(), nullptr);
    return true;
}

// Asks until the user types a number above 0 (for example litres, price or cost).
// If the input ends, it returns 1.0 so that the caller can carry on safely.
double readPositiveDouble(const std::string& prompt) {
    std::string line;
    double value = 1.0;
    bool isValid = false;

    do {
        if (!readLine(prompt, line)) {
            return 1.0;
        }

        if (!parseDecimal(trimText(line), value)) {
            std::cout << "  Invalid input: please enter a positive number such as 12.5.\n";
        } else if (value <= 0.0) {
            std::cout << "  The value must be greater than zero.\n";
        } else {
            isValid = true;
        }
    } while (!isValid);

    return value;
}

// Returns the text with every letter changed to lower case.
static std::string toLowerText(const std::string& text) {
    std::string result = text;

    for (std::size_t i = 0; i < result.size(); i++) {
        result[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(result[i])));
    }

    return result;
}

// Asks until the user types some text. Rejects empty text, text longer than MAX_TEXT_LEN
// and the '|' character (it separates the fields in the data files).
// If the input ends, it returns an empty string.
std::string readNonEmptyLine(const std::string& prompt) {
    std::string line;
    std::string text = "";
    bool isValid = false;

    do {
        if (!readLine(prompt, line)) {
            return "";
        }

        text = trimText(line);

        if (text.empty()) {
            std::cout << "  This cannot be empty.\n";
        } else if (text.find(FIELD_SEPARATOR) != std::string::npos) {
            std::cout << "  The character '" << FIELD_SEPARATOR << "' is not allowed.\n";
        } else if (text.size() > static_cast<std::size_t>(MAX_TEXT_LEN)) {
            std::cout << "  Too long: please use at most " << MAX_TEXT_LEN << " characters.\n";
        } else {
            isValid = true;
        }
    } while (!isValid);

    return text;
}

// Asks until the user types a real date in the form DD-MM-YYYY (parseDate does the checking).
// If the input ends, it returns today's date.
Date readDate(const std::string& prompt) {
    std::string line;
    Date date = {1, 1, 2026};
    bool isValid = false;

    do {
        if (!readLine(prompt, line)) {
            return getTodayDate();
        }

        if (parseDate(trimText(line), date)) {
            isValid = true;
        } else {
            std::cout << "  Invalid date: use a real date in the form DD-MM-YYYY, "
                      << "for example 05-03-2026.\n";
        }
    } while (!isValid);

    return date;
}

// Asks until the user answers y / yes or n / no (any letter case).
// If the input ends, it returns false, which is the safe answer for a confirmation.
bool readYesNo(const std::string& prompt) {
    std::string line;
    std::string answer = "";
    bool isValid = false;
    bool isYes = false;

    do {
        if (!readLine(prompt, line)) {
            return false;
        }

        answer = toLowerText(trimText(line));

        if (answer == "y" || answer == "yes") {
            isYes = true;
            isValid = true;
        } else if (answer == "n" || answer == "no") {
            isYes = false;
            isValid = true;
        } else {
            std::cout << "  Please answer y or n.\n";
        }
    } while (!isValid);

    return isYes;
}

// ---------------------------------------------------------------
// Part 2: printing helpers, alerts and the main menu
// ---------------------------------------------------------------

// Returns a whole number with thousands separators, for example 18420 becomes "18,420".
static std::string formatWithCommas(int number) {
    std::string digits = std::to_string(number < 0 ? -number : number);
    std::string text = "";
    int placed = 0;

    // Build the text from the last digit backwards and add a comma after every 3 digits.
    for (int i = static_cast<int>(digits.size()) - 1; i >= 0; i--) {
        text = digits[i] + text;
        placed++;
        if (placed % 3 == 0 && i > 0) {
            text = "," + text;
        }
    }

    if (number < 0) {
        text = "-" + text;
    }

    return text;
}

// Returns an amount of money rounded to whole rupees, for example "Rs 2,400".
static std::string formatRs(double amount) {
    return "Rs " + formatWithCommas(static_cast<int>(std::lround(amount)));
}

// Prints one separator line made of the given character.
static void printRule(char symbol) {
    std::cout << std::string(UI_WIDTH, symbol) << "\n";
}

// Prints a title between two separator lines.
static void printHeading(const std::string& title) {
    printRule('-');
    std::cout << "  " << title << "\n";
    printRule('-');
}

// Prints one numbered menu line, for example "  1. Manage vehicles".
static void printMenuOption(int number, const std::string& text) {
    std::cout << "  " << number << ". " << text << "\n";
}

// Prints one alert line, for example:
//   [!] Motorcycle A: Oil change overdue by 120 km (was due at 18,300 km)
static void printAlertLine(const Vehicle& vehicle, const Alert& alert) {
    int dueAtKm = vehicle.odometerKm + alert.kmRemaining;
    std::string serviceName = serviceTypeName(alert.type);

    switch (alert.level) {
        case ALERT_OVERDUE:
            std::cout << "  [!] " << vehicle.name << ": " << serviceName
                      << " overdue by " << formatWithCommas(-alert.kmRemaining)
                      << " km (was due at " << formatWithCommas(dueAtKm) << " km)\n";
            break;
        case ALERT_DUE_SOON:
            if (alert.kmRemaining == 0) {
                std::cout << "  [i] " << vehicle.name << ": " << serviceName
                          << " due now (due at " << formatWithCommas(dueAtKm) << " km)\n";
            } else {
                std::cout << "  [i] " << vehicle.name << ": " << serviceName
                          << " due in " << formatWithCommas(alert.kmRemaining)
                          << " km (due at " << formatWithCommas(dueAtKm) << " km)\n";
            }
            break;
        default:
            break;      // ALERT_OK is never shown
    }
}

// Prints the start-up banner and every alert, overdue items first (the safety-critical ones).
// Alerts of unknown vehicles are skipped.
void showAlerts(const Database& db, const Alert alerts[], int alertCount) {
    printRule('=');
    std::cout << "  VEHICLE CARE MANAGER\n";
    printRule('=');
    std::cout << "\nALERTS\n";

    int shownCount = 0;

    // Pass 0 prints the overdue alerts, pass 1 prints the due-soon alerts.
    for (int pass = 0; pass < 2; pass++) {
        AlertLevel wantedLevel = (pass == 0) ? ALERT_OVERDUE : ALERT_DUE_SOON;

        for (int i = 0; i < alertCount; i++) {
            if (alerts[i].level != wantedLevel) {
                continue;
            }

            int vehicleIndex = findVehicleIndexById(db, alerts[i].vehicleId);
            if (vehicleIndex == -1) {
                continue;
            }

            printAlertLine(db.vehicles[vehicleIndex], alerts[i]);
            shownCount++;
        }
    }

    if (shownCount == 0) {
        std::cout << "  No maintenance alerts.\n";
    }

    std::cout << "\n";
}

// Prints the numbered main menu.
void showMainMenu() {
    printRule('-');
    std::cout << "  MAIN MENU\n";
    printRule('-');
    printMenuOption(MENU_VEHICLES, "Manage vehicles");
    printMenuOption(MENU_REFUEL, "Log a refuel");
    printMenuOption(MENU_MAINTENANCE, "Maintenance (oil check, oil change, filter change)");
    printMenuOption(MENU_ANALYTICS, "Mileage and cost summaries");
    printMenuOption(MENU_EXIT, "Exit and save");
    printRule('-');
}

// Shows the menu again and again until the user chooses Exit, and sends each valid
// choice to the screen of the module that owns it.
void runMainLoop(Database& db) {
    int choice = MENU_EXIT;

    do {
        showMainMenu();
        choice = readIntInRange("Enter your choice: ", MENU_EXIT, MENU_ANALYTICS);
        std::cout << "\n";

        switch (choice) {
            case MENU_VEHICLES:
                vehicleMenu(db);
                break;
            case MENU_REFUEL:
                refuelScreen(db);
                break;
            case MENU_MAINTENANCE:
                maintenanceScreen(db);
                break;
            case MENU_ANALYTICS:
                analyticsScreen(db);
                break;
            case MENU_EXIT:
                std::cout << "Saving your data. Goodbye!\n";
                break;
            default:
                break;      // cannot happen: readIntInRange only returns 0 to 4
        }
    } while (choice != MENU_EXIT);
}

// ---------------------------------------------------------------
// Part 3: shared helpers for the module screens
// ---------------------------------------------------------------

// Returns the name of a vehicle type for display.
static const char* vehicleTypeName(VehicleType type) {
    return (type == VEHICLE_BIKE) ? "Bike" : "Car";
}

// Returns the name of a fuel type for display.
static const char* fuelTypeName(FuelType fuelType) {
    switch (fuelType) {
        case FUEL_PETROL:
            return "Petrol";
        case FUEL_DIESEL:
            return "Diesel";
        case FUEL_CNG:
            return "CNG";
        case FUEL_HYBRID:
            return "Hybrid";
    }
    return "Unknown";
}

// Prints all vehicles as a numbered table (the numbers are what the user selects).
static void printVehicleList(const Database& db) {
    std::cout << std::left;
    std::cout << "  " << std::setw(4) << "No." << std::setw(20) << "Name"
              << std::setw(12) << "Reg. no." << std::setw(6) << "Type"
              << std::setw(9) << "Fuel" << "Odometer\n";

    for (int i = 0; i < db.vehicleCount; i++) {
        const Vehicle& vehicle = db.vehicles[i];
        std::cout << "  " << std::setw(4) << (i + 1)
                  << std::setw(20) << vehicle.name.substr(0, 19)
                  << std::setw(12) << vehicle.registration
                  << std::setw(6) << vehicleTypeName(vehicle.type)
                  << std::setw(9) << fuelTypeName(vehicle.fuelType)
                  << formatWithCommas(vehicle.odometerKm) << " km\n";
    }

    std::cout << std::right;
}

// Lets the user pick one vehicle from the list. Returns its id, or -1 if there are no
// vehicles or the user cancels.
static int chooseVehicleId(const Database& db) {
    if (db.vehicleCount == 0) {
        std::cout << "  There are no vehicles yet. Add one from 'Manage vehicles' first.\n";
        return -1;
    }

    printVehicleList(db);
    int number = readIntInRange("Select a vehicle number (0 to cancel): ", 0, db.vehicleCount);

    if (number == 0) {
        return -1;
    }

    return db.vehicles[number - 1].id;
}

// Prints average mileage and fuel cost per km of one vehicle (or why they are not available).
static void printMileageSummary(const Database& db, int vehicleId) {
    double kmPerLitre = 0.0;
    double rsPerKm = 0.0;

    std::ios::fmtflags oldFlags = std::cout.flags();
    std::streamsize oldPrecision = std::cout.precision();
    std::cout << std::fixed << std::setprecision(1);

    if (calcAverageMileage(db, vehicleId, kmPerLitre)) {
        std::cout << "  Average mileage ......... " << kmPerLitre << " km/l\n";
    } else {
        std::cout << "  Average mileage ......... not enough data (needs two full-tank refuels)\n";
    }

    if (calcFuelCostPerKm(db, vehicleId, rsPerKm)) {
        std::cout << "  Fuel cost per km ........ Rs " << rsPerKm << "\n";
    } else {
        std::cout << "  Fuel cost per km ........ not enough data (needs two refuels)\n";
    }

    std::cout.flags(oldFlags);
    std::cout.precision(oldPrecision);
}

// ---------------------------------------------------------------
// Part 4: vehicle screens (M2)
// ---------------------------------------------------------------

// Asks for a registration number until it is valid and not used by another vehicle.
// ownId is the vehicle being edited (-1 when adding). Returns false if the input ended.
static bool readRegistration(const Database& db, int ownId, char registration[]) {
    bool isValid = false;

    do {
        std::string text = readNonEmptyLine("Registration number (letters, digits and '-'): ");
        if (text.empty()) {
            return false;       // input ended
        }

        if (text.size() >= static_cast<std::size_t>(MAX_REG_LEN)
            || !isValidRegistration(text.c_str())) {
            std::cout << "  Invalid registration: use 1 to " << (MAX_REG_LEN - 1)
                      << " letters, digits or '-'.\n";
            continue;
        }

        int sameIndex = findVehicleIndexByRegistration(db, text.c_str());
        if (sameIndex != -1 && db.vehicles[sameIndex].id != ownId) {
            std::cout << "  Another vehicle already uses this registration number.\n";
            continue;
        }

        std::strncpy(registration, text.c_str(), MAX_REG_LEN - 1);
        registration[MAX_REG_LEN - 1] = '\0';
        isValid = true;
    } while (!isValid);

    return true;
}

// Asks whether to use the default service intervals and, if not, reads the three intervals.
static void readServiceIntervals(Vehicle& vehicle) {
    std::cout << "  Default intervals: oil change " << DEFAULT_OIL_CHANGE_KM
              << " km, oil check " << DEFAULT_OIL_CHECK_KM
              << " km, filter change " << DEFAULT_FILTER_KM << " km.\n";
    if (readYesNo("Use the default service intervals? (y/n): ")) {
        vehicle.oilChangeIntervalKm = DEFAULT_OIL_CHANGE_KM;
        vehicle.oilCheckIntervalKm = DEFAULT_OIL_CHECK_KM;
        vehicle.filterIntervalKm = DEFAULT_FILTER_KM;
    } else {
        std::cout << "  Use the values from your vehicle's manual.\n";
        vehicle.oilChangeIntervalKm = readIntInRange("Oil change interval in km: ", 1, MAX_INTERVAL_KM);
        vehicle.oilCheckIntervalKm = readIntInRange("Oil level check interval in km: ", 1, MAX_INTERVAL_KM);
        vehicle.filterIntervalKm = readIntInRange("Filter change interval in km: ", 1, MAX_INTERVAL_KM);
    }
}

// Reads every detail of a vehicle (for adding or editing). The id is not set here.
// Returns false if the user's input ended before the details were complete.
static bool readVehicleDetails(const Database& db, int ownId, Vehicle& vehicle) {
    std::string name = readNonEmptyLine("Vehicle name (for example Motorcycle A): ");
    if (name.empty()) {
        return false;
    }
    vehicle.name = name;

    if (!readRegistration(db, ownId, vehicle.registration)) {
        return false;
    }

    int typeChoice = readIntInRange("Type (1 = Bike, 2 = Car): ", 1, 2);
    vehicle.type = (typeChoice == 1) ? VEHICLE_BIKE : VEHICLE_CAR;

    std::cout << "  Fuel types: 1 = Petrol, 2 = Diesel, 3 = CNG, 4 = Hybrid\n";
    int fuelChoice = readIntInRange("Fuel type: ", 1, 4);
    vehicle.fuelType = static_cast<FuelType>(fuelChoice - 1);

    vehicle.odometerKm = readIntInRange("Current odometer reading in km: ", 0, MAX_ODOMETER_KM);

    readServiceIntervals(vehicle);

    // If the keyboard input ended in the middle, the answers above are only defaults.
    return !std::cin.eof();
}

// Screen: add a new vehicle.
static void addVehicleScreen(Database& db) {
    std::cout << "Enter the details of the new vehicle.\n";

    Vehicle vehicle;
    if (!readVehicleDetails(db, -1, vehicle)) {
        std::cout << "  Cancelled: the vehicle was not added.\n";
        return;
    }

    int newId = addVehicle(db, vehicle);
    if (newId == -1) {
        std::cout << "  The vehicle could not be added. Please check the details.\n";
        return;
    }

    sortVehiclesByName(db);
    std::cout << "  Vehicle '" << vehicle.name << "' added.\n";
}

// Screen: change the details of an existing vehicle.
static void editVehicleScreen(Database& db) {
    int vehicleId = chooseVehicleId(db);
    if (vehicleId == -1) {
        return;
    }

    std::cout << "Enter the new details (the odometer can only go up).\n";

    Vehicle vehicle;
    if (!readVehicleDetails(db, vehicleId, vehicle)) {
        std::cout << "  Cancelled: the vehicle was not changed.\n";
        return;
    }

    if (editVehicle(db, vehicleId, vehicle)) {
        sortVehiclesByName(db);
        std::cout << "  Vehicle updated.\n";
    } else {
        std::cout << "  The vehicle could not be updated. Please check the details.\n";
    }
}

// Screen: remove a vehicle together with all of its records, after confirmation.
static void removeVehicleScreen(Database& db) {
    int vehicleId = chooseVehicleId(db);
    if (vehicleId == -1) {
        return;
    }

    std::cout << "  This also deletes all fuel logs, service records and expenses of the vehicle.\n";
    if (!readYesNo("Are you sure you want to remove it? (y/n): ")) {
        std::cout << "  Nothing was removed.\n";
        return;
    }

    if (removeVehicle(db, vehicleId)) {
        std::cout << "  Vehicle removed.\n";
    } else {
        std::cout << "  The vehicle could not be removed.\n";
    }
}

// Vehicle sub-menu: list, add, edit and remove vehicles.
void vehicleMenu(Database& db) {
    int choice = VMENU_BACK;

    do {
        printHeading("MANAGE VEHICLES");
        printMenuOption(VMENU_LIST, "List vehicles");
        printMenuOption(VMENU_ADD, "Add a vehicle");
        printMenuOption(VMENU_EDIT, "Edit a vehicle");
        printMenuOption(VMENU_REMOVE, "Remove a vehicle");
        printMenuOption(VMENU_BACK, "Back to the main menu");
        printRule('-');

        choice = readIntInRange("Enter your choice: ", VMENU_BACK, VMENU_REMOVE);
        std::cout << "\n";

        switch (choice) {
            case VMENU_LIST:
                if (db.vehicleCount == 0) {
                    std::cout << "  There are no vehicles yet.\n";
                } else {
                    printVehicleList(db);
                }
                break;
            case VMENU_ADD:
                addVehicleScreen(db);
                break;
            case VMENU_EDIT:
                editVehicleScreen(db);
                break;
            case VMENU_REMOVE:
                removeVehicleScreen(db);
                break;
            default:
                break;
        }

        std::cout << "\n";
    } while (choice != VMENU_BACK);
}

// ---------------------------------------------------------------
// Part 5: refuel screens (M3)
// ---------------------------------------------------------------

// Screen: read one refuel entry for a vehicle and store it.
static void addRefuelScreen(Database& db, int vehicleId) {
    int vehicleIndex = findVehicleIndexById(db, vehicleId);
    if (vehicleIndex == -1) {
        return;
    }

    int currentOdometer = db.vehicles[vehicleIndex].odometerKm;
    std::cout << "  Current odometer: " << formatWithCommas(currentOdometer) << " km\n";

    FuelLog log;
    log.vehicleId = vehicleId;
    log.date = readDate("Refuel date (DD-MM-YYYY): ");
    log.odometerKm = readIntInRange("Odometer reading in km: ", currentOdometer, MAX_ODOMETER_KM);
    log.litres = readPositiveDouble("Litres purchased: ");
    log.pricePerLitre = readPositiveDouble("Price per litre in Rs: ");
    log.isFullTank = readYesNo("Was the tank filled completely? (y/n): ");

    if (!addFuelLog(db, log)) {
        std::cout << "  The refuel could not be saved. Please check the values.\n";
        return;
    }

    std::cout << "  Refuel saved. Cost: " << formatRs(fuelLogCost(log)) << ".\n\n";
    printMileageSummary(db, vehicleId);
}

// Screen: list the refuel history of one vehicle.
static void printRefuelHistory(const Database& db, int vehicleId) {
    int shownCount = 0;

    std::ios::fmtflags oldFlags = std::cout.flags();
    std::streamsize oldPrecision = std::cout.precision();
    std::cout << std::left;

    for (int i = 0; i < db.fuelLogCount; i++) {
        const FuelLog& log = db.fuelLogs[i];
        if (log.vehicleId != vehicleId) {
            continue;
        }

        if (shownCount == 0) {
            std::cout << "  " << std::setw(12) << "Date" << std::setw(12) << "Odometer"
                      << std::setw(9) << "Litres" << std::setw(11) << "Rs/litre"
                      << std::setw(10) << "Cost" << "Full tank\n";
        }

        std::cout << "  " << std::setw(12) << dateToString(log.date)
                  << std::setw(12) << formatWithCommas(log.odometerKm)
                  << std::fixed << std::setprecision(1) << std::setw(9) << log.litres
                  << std::setw(11) << log.pricePerLitre
                  << std::setw(10) << formatWithCommas(static_cast<int>(std::lround(fuelLogCost(log))))
                  << (log.isFullTank ? "yes" : "no") << "\n";
        shownCount++;
    }

    std::cout.flags(oldFlags);
    std::cout.precision(oldPrecision);

    if (shownCount == 0) {
        std::cout << "  There are no refuel records for this vehicle yet.\n";
    }
}

// Refuel sub-menu: log a refuel, show mileage, show history.
void refuelScreen(Database& db) {
    int vehicleId = chooseVehicleId(db);
    if (vehicleId == -1) {
        return;
    }

    int choice = FMENU_BACK;

    do {
        int vehicleIndex = findVehicleIndexById(db, vehicleId);
        if (vehicleIndex == -1) {
            return;
        }

        std::cout << "\n";
        printHeading("REFUEL: " + db.vehicles[vehicleIndex].name);
        printMenuOption(FMENU_ADD, "Log a refuel");
        printMenuOption(FMENU_MILEAGE, "Show mileage and fuel cost per km");
        printMenuOption(FMENU_HISTORY, "Show refuel history");
        printMenuOption(FMENU_BACK, "Back to the main menu");
        printRule('-');

        choice = readIntInRange("Enter your choice: ", FMENU_BACK, FMENU_HISTORY);
        std::cout << "\n";

        switch (choice) {
            case FMENU_ADD:
                addRefuelScreen(db, vehicleId);
                break;
            case FMENU_MILEAGE:
                printMileageSummary(db, vehicleId);
                break;
            case FMENU_HISTORY:
                printRefuelHistory(db, vehicleId);
                break;
            default:
                break;
        }
    } while (choice != FMENU_BACK);
}

// ---------------------------------------------------------------
// Part 6: maintenance screens (M4)
// ---------------------------------------------------------------

// Prints, for every service type, when it was last done and how far away the next one is.
static void printMaintenanceStatus(const Database& db, const Vehicle& vehicle) {
    std::cout << "  Odometer now: " << formatWithCommas(vehicle.odometerKm) << " km\n";

    for (int t = 0; t < SERVICE_TYPE_COUNT; t++) {
        ServiceType type = static_cast<ServiceType>(t);
        int lastOdometer = lastServiceOdometer(db, vehicle.id, type);
        int kmRemaining = kmUntilDue(db, vehicle, type);

        std::cout << "  " << std::left << std::setw(17) << serviceTypeName(type) << std::right;

        if (lastOdometer == -1) {
            std::cout << "last done: never recorded    ";
        } else {
            std::cout << "last done: " << std::left << std::setw(7)
                      << formatWithCommas(lastOdometer) << std::right << " km  ";
        }

        switch (getAlertLevel(kmRemaining)) {
            case ALERT_OVERDUE:
                std::cout << "[!] OVERDUE by " << formatWithCommas(-kmRemaining) << " km\n";
                break;
            case ALERT_DUE_SOON:
                std::cout << "[i] due in " << formatWithCommas(kmRemaining) << " km\n";
                break;
            default:
                std::cout << "OK, due in " << formatWithCommas(kmRemaining) << " km\n";
                break;
        }
    }
}

// Asks which service was done and returns the matching ServiceType.
static ServiceType readServiceType() {
    std::cout << "  Service types: 1 = Oil change, 2 = Oil level check, 3 = Filter change\n";
    int typeChoice = readIntInRange("Service type: ", 1, 3);

    if (typeChoice == 1) {
        return SERVICE_OIL_CHANGE;
    }
    if (typeChoice == 2) {
        return SERVICE_OIL_LEVEL_CHECK;
    }
    return SERVICE_FILTER_CHANGE;
}

// Asks for the cost of a service. A level check costs nothing unless oil was topped up.
static double readServiceCost(ServiceType type) {
    if (type == SERVICE_OIL_LEVEL_CHECK) {
        if (readYesNo("Did you add oil? (y/n): ")) {
            return readPositiveDouble("Cost of the oil in Rs: ");
        }
        return 0.0;
    }
    return readPositiveDouble("Total cost in Rs: ");
}

// Screen: read one service record (oil check, oil change or filter change) and store it.
static void recordServiceScreen(Database& db, int vehicleId) {
    int vehicleIndex = findVehicleIndexById(db, vehicleId);
    if (vehicleIndex == -1) {
        return;
    }

    int currentOdometer = db.vehicles[vehicleIndex].odometerKm;

    ServiceRecord record;
    record.vehicleId = vehicleId;
    record.type = readServiceType();

    std::cout << "  Current odometer: " << formatWithCommas(currentOdometer) << " km\n";
    record.date = readDate("Service date (DD-MM-YYYY): ");
    record.odometerKm = readIntInRange("Odometer reading in km: ", currentOdometer, MAX_ODOMETER_KM);

    record.cost = readServiceCost(record.type);

    record.notes = "";
    if (readYesNo("Add a note? (y/n): ")) {
        record.notes = readNonEmptyLine("Note: ");
    }

    if (!addServiceRecord(db, record)) {
        std::cout << "  The record could not be saved. Check the date and that the odometer\n"
                  << "  is not lower than the earlier records.\n";
        return;
    }

    std::cout << "  " << serviceTypeName(record.type) << " recorded.\n\n";
    printMaintenanceStatus(db, db.vehicles[vehicleIndex]);
}

// Screen: list the service records of one vehicle.
static void printServiceHistory(const Database& db, int vehicleId) {
    int shownCount = 0;

    for (int i = 0; i < db.serviceRecordCount; i++) {
        const ServiceRecord& record = db.serviceRecords[i];
        if (record.vehicleId != vehicleId) {
            continue;
        }

        if (shownCount == 0) {
            std::cout << std::left << "  " << std::setw(12) << "Date" << std::setw(12) << "Odometer"
                      << std::setw(17) << "Service" << std::setw(10) << "Cost" << "Notes\n"
                      << std::right;
        }

        std::cout << std::left << "  " << std::setw(12) << dateToString(record.date)
                  << std::setw(12) << formatWithCommas(record.odometerKm)
                  << std::setw(17) << serviceTypeName(record.type)
                  << std::setw(10) << formatWithCommas(static_cast<int>(std::lround(record.cost)))
                  << record.notes << std::right << "\n";
        shownCount++;
    }

    if (shownCount == 0) {
        std::cout << "  There are no service records for this vehicle yet.\n";
    }
}

// Maintenance sub-menu: record a service, show what is due, show the history.
void maintenanceScreen(Database& db) {
    int vehicleId = chooseVehicleId(db);
    if (vehicleId == -1) {
        return;
    }

    int choice = MMENU_BACK;

    do {
        int vehicleIndex = findVehicleIndexById(db, vehicleId);
        if (vehicleIndex == -1) {
            return;
        }

        std::cout << "\n";
        printHeading("MAINTENANCE: " + db.vehicles[vehicleIndex].name);
        printMenuOption(MMENU_RECORD, "Record an oil check, oil change or filter change");
        printMenuOption(MMENU_STATUS, "Show what is due");
        printMenuOption(MMENU_HISTORY, "Show service history");
        printMenuOption(MMENU_BACK, "Back to the main menu");
        printRule('-');

        choice = readIntInRange("Enter your choice: ", MMENU_BACK, MMENU_HISTORY);
        std::cout << "\n";

        switch (choice) {
            case MMENU_RECORD:
                recordServiceScreen(db, vehicleId);
                break;
            case MMENU_STATUS:
                printMaintenanceStatus(db, db.vehicles[vehicleIndex]);
                break;
            case MMENU_HISTORY:
                printServiceHistory(db, vehicleId);
                break;
            default:
                break;
        }
    } while (choice != MMENU_BACK);
}

// ---------------------------------------------------------------
// Part 7: analytics screens (M5)
// ---------------------------------------------------------------

// Returns the change from previous to current as text, for example "+12%" or "-5%".
// Returns "n/a" when there is no previous amount to compare with.
static std::string changeText(double previous, double current) {
    double percent = 0.0;

    if (!percentChange(previous, current, percent)) {
        return "n/a";
    }

    std::ostringstream text;
    text << std::fixed << std::setprecision(0) << std::showpos << percent << "%";
    return text.str();
}

// Prints one row of the comparison table: label, current amount, previous amount, % change.
static void printComparisonRow(const std::string& label, double current, double previous) {
    std::cout << std::left << "  " << std::setw(12) << label
              << std::setw(14) << formatRs(current)
              << std::setw(14) << formatRs(previous)
              << changeText(previous, current) << "\n";
}

// Prints the expenses of the current week/month next to the previous one, by category.
static void printPeriodComparison(const Database& db, const Vehicle& vehicle, PeriodType type) {
    Date today = getTodayDate();
    double matrix[MAX_PERIODS][EXPENSE_CATEGORY_COUNT] = {};
    buildCostMatrix(db, vehicle.id, type, today, 2, matrix);

    std::string currentName = (type == PERIOD_WEEK) ? "This week" : "This month";
    std::string previousName = (type == PERIOD_WEEK) ? "Last week" : "Last month";

    std::cout << "  " << currentName << ": " << dateToString(periodStart(today, type, 0))
              << " to " << dateToString(periodEnd(today, type, 0)) << "\n";
    std::cout << "  " << previousName << ": " << dateToString(periodStart(today, type, 1))
              << " to " << dateToString(periodEnd(today, type, 1)) << "\n\n";

    std::cout << std::left << "  " << std::setw(12) << "Category" << std::setw(14) << currentName
              << std::setw(14) << previousName << "Change\n";

    for (int c = 0; c < EXPENSE_CATEGORY_COUNT; c++) {
        ExpenseCategory category = static_cast<ExpenseCategory>(c);
        printComparisonRow(categoryName(category), matrix[0][c], matrix[1][c]);
    }

    printComparisonRow("TOTAL", rowTotal(matrix, 0), rowTotal(matrix, 1));
    std::cout << std::right;
}

// Analytics sub-menu: mileage, weekly costs and monthly costs of one vehicle.
void analyticsScreen(const Database& db) {
    int vehicleId = chooseVehicleId(db);
    if (vehicleId == -1) {
        return;
    }

    int choice = AMENU_BACK;

    do {
        int vehicleIndex = findVehicleIndexById(db, vehicleId);
        if (vehicleIndex == -1) {
            return;
        }

        const Vehicle& vehicle = db.vehicles[vehicleIndex];

        std::cout << "\n";
        printHeading("SUMMARIES: " + vehicle.name);
        printMenuOption(AMENU_MILEAGE, "Mileage and fuel cost per km");
        printMenuOption(AMENU_WEEKLY, "Expenses: this week vs last week");
        printMenuOption(AMENU_MONTHLY, "Expenses: this month vs last month");
        printMenuOption(AMENU_BACK, "Back to the main menu");
        printRule('-');

        choice = readIntInRange("Enter your choice: ", AMENU_BACK, AMENU_MONTHLY);
        std::cout << "\n";

        switch (choice) {
            case AMENU_MILEAGE:
                std::cout << "MILEAGE\n";
                printMileageSummary(db, vehicleId);
                break;
            case AMENU_WEEKLY:
                std::cout << "EXPENSES: THIS WEEK vs LAST WEEK\n";
                printPeriodComparison(db, vehicle, PERIOD_WEEK);
                break;
            case AMENU_MONTHLY:
                std::cout << "EXPENSES: THIS MONTH vs LAST MONTH\n";
                printPeriodComparison(db, vehicle, PERIOD_MONTH);
                break;
            default:
                break;
        }
    } while (choice != AMENU_BACK);
}