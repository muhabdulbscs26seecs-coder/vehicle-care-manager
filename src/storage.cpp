// storage.cpp - M6: saving and loading the data files, and exporting a text report.
// Owner: Muhammad Abdullah.
//
// The program keeps four text files, one record per line, fields separated by '|':
//   vehicles.txt, fuel_logs.txt, service_records.txt, expenses.txt

#include "storage.h"
#include "vehicles.h"
#include "datetime_utils.h"
#include "fuel.h"
#include "maintenance.h"
#include "analytics.h"
#include <cmath>
#include <cstring>
#include <filesystem>   // used ONLY by makeFolderIfNeeded below
#include <fstream>
#include <iomanip>
#include <limits>
#include <string>

// ---------------------------------------------------------------
// Part 1: small helpers
// ---------------------------------------------------------------

// Tells loadOneFile which kind of line it is reading, so it knows which parse function to call.
enum DataFileKind { KIND_VEHICLES, KIND_FUEL_LOGS, KIND_SERVICE_RECORDS, KIND_EXPENSES };

// Joins a folder and a file name into one path, for example "data" + "vehicles.txt"
// gives "data/vehicles.txt". An empty folder means "the current folder".
static std::string pathFor(const std::string& folder, const char* name) {
    if (folder.empty()) {
        return name;
    }
    char lastLetter = folder[folder.size() - 1];
    if (lastLetter == '/' || lastLetter == '\\') {
        return folder + name;
    }
    return folder + "/" + name;
}

// Creates the data folder (and any missing parent folders) if it does not exist yet.
// Returns false if the folder could not be created.
// NOTE: this is the only function in the project that needs <filesystem>, because plain
// file streams cannot create folders. Without it the very first save would silently fail.
static bool makeFolderIfNeeded(const std::string& folder) {
    if (folder.empty()) {
        return true;
    }
    std::error_code error;
    std::filesystem::create_directories(folder, error);
    return !error;
}

// Returns true if the text can be written to a data file: it must not contain the
// field separator '|' or a line break, because they would break the record apart.
static bool isSafeForDataFile(const std::string& text) {
    return text.find_first_of("|\r\n") == std::string::npos;
}

// Converts text such as "42" into a whole number that is 0 or more and fits in an int.
// Returns false (and leaves 'value' unchanged) for anything else, e.g. "4x2", "-5" or "".
static bool parseNonNegativeInt(const std::string& text, int& value) {
    // std::stoll throws an error for bad text, so we catch it and answer false instead.
    try {
        std::size_t charactersUsed = 0;
        long long number = std::stoll(text, &charactersUsed);

        if (charactersUsed != text.size()) {
            return false;       // extra characters after the number, like "12abc"
        }
        if (number < 0 || number > std::numeric_limits<int>::max()) {
            return false;
        }
        value = static_cast<int>(number);
        return true;
    } catch (...) {
        return false;
    }
}

// Converts text such as "12.5" into a decimal number that is 0 or more (and not infinity/NaN).
// Returns false (and leaves 'value' unchanged) for anything else.
static bool parseNonNegativeDouble(const std::string& text, double& value) {
    try {
        std::size_t charactersUsed = 0;
        double number = std::stod(text, &charactersUsed);

        if (charactersUsed != text.size()) {
            return false;
        }
        if (!std::isfinite(number) || number < 0) {
            return false;
        }
        value = number;
        return true;
    } catch (...) {
        return false;
    }
}

// Splits "a|b|c" into fields[0]="a", fields[1]="b", fields[2]="c".
// Returns the number of fields found, or -1 if the line has MORE than maxFields fields.
int splitFields(const std::string& line, std::string fields[], int maxFields) {
    if (maxFields <= 0) {
        return 0;
    }

    int count = 0;
    std::size_t start = 0;      // where the current field begins

    while (count < maxFields) {
        std::size_t end = line.find(FIELD_SEPARATOR, start);    // npos = no more separators

        if (end == std::string::npos) {
            fields[count] = line.substr(start);                 // last field: take the rest
            count++;
            return count;
        }

        fields[count] = line.substr(start, end - start);
        count++;
        start = end + 1;
    }

    return -1;      // the array is full but the line still has more fields
}

// ---------------------------------------------------------------
// Part 2: saving
// ---------------------------------------------------------------

// Returns true if every text in the database can be written safely to the data files.
static bool allTextIsSafe(const Database& db) {
    for (int i = 0; i < db.vehicleCount; ++i) {
        if (!isSafeForDataFile(db.vehicles[i].name) ||
            !isSafeForDataFile(db.vehicles[i].registration)) {
            return false;
        }
    }
    for (int i = 0; i < db.serviceRecordCount; ++i) {
        if (!isSafeForDataFile(db.serviceRecords[i].notes)) {
            return false;
        }
    }
    for (int i = 0; i < db.expenseCount; ++i) {
        if (!isSafeForDataFile(db.expenses[i].description)) {
            return false;
        }
    }
    return true;
}

// Writes one line per vehicle: id|name|registration|type|fuelType|odometer|3 intervals.
static void writeVehicles(std::ofstream& out, const Database& db) {
    const char sep = FIELD_SEPARATOR;
    for (int i = 0; i < db.vehicleCount; ++i) {
        const Vehicle& x = db.vehicles[i];
        out << x.id << sep << x.name << sep << x.registration << sep << x.type << sep << x.fuelType
            << sep << x.odometerKm << sep << x.oilChangeIntervalKm << sep << x.oilCheckIntervalKm
            << sep << x.filterIntervalKm << '\n';
    }
}

// Writes one line per refuel: vehicleId|date|odometer|litres|pricePerLitre|full(1 or 0).
static void writeFuelLogs(std::ofstream& out, const Database& db) {
    const char sep = FIELD_SEPARATOR;
    for (int i = 0; i < db.fuelLogCount; ++i) {
        const FuelLog& x = db.fuelLogs[i];
        out << x.vehicleId << sep << dateToString(x.date) << sep << x.odometerKm << sep << x.litres
            << sep << x.pricePerLitre << sep << (x.isFullTank ? 1 : 0) << '\n';
    }
}

// Writes one line per service: vehicleId|date|odometer|type|cost|notes.
static void writeServiceRecords(std::ofstream& out, const Database& db) {
    const char sep = FIELD_SEPARATOR;
    for (int i = 0; i < db.serviceRecordCount; ++i) {
        const ServiceRecord& x = db.serviceRecords[i];
        out << x.vehicleId << sep << dateToString(x.date) << sep << x.odometerKm << sep << x.type
            << sep << x.cost << sep << x.notes << '\n';
    }
}

// Writes one line per expense: vehicleId|date|category|amount|description.
static void writeExpenses(std::ofstream& out, const Database& db) {
    const char sep = FIELD_SEPARATOR;
    for (int i = 0; i < db.expenseCount; ++i) {
        const Expense& x = db.expenses[i];
        out << x.vehicleId << sep << dateToString(x.date) << sep << x.category << sep << x.amount
            << sep << x.description << '\n';
    }
}

// Saves the whole database into the four data files inside 'folder'.
// Returns true only if every file was written without an error.
bool saveDatabase(const Database& db, const std::string& folder) {
    // Check the texts first, so we never start overwriting files with half-valid data.
    if (!allTextIsSafe(db)) {
        return false;
    }
    if (!makeFolderIfNeeded(folder)) {
        return false;
    }

    std::ofstream vehiclesFile(pathFor(folder, "vehicles.txt"));
    std::ofstream fuelFile(pathFor(folder, "fuel_logs.txt"));
    std::ofstream serviceFile(pathFor(folder, "service_records.txt"));
    std::ofstream expensesFile(pathFor(folder, "expenses.txt"));
    if (!vehiclesFile || !fuelFile || !serviceFile || !expensesFile) {
        return false;
    }

    // Enough digits that a decimal number is read back exactly as it was saved.
    fuelFile << std::setprecision(std::numeric_limits<double>::max_digits10);
    serviceFile << std::setprecision(std::numeric_limits<double>::max_digits10);
    expensesFile << std::setprecision(std::numeric_limits<double>::max_digits10);

    writeVehicles(vehiclesFile, db);
    writeFuelLogs(fuelFile, db);
    writeServiceRecords(serviceFile, db);
    writeExpenses(expensesFile, db);

    vehiclesFile.close();
    fuelFile.close();
    serviceFile.close();
    expensesFile.close();
    return !vehiclesFile.fail() && !fuelFile.fail() && !serviceFile.fail() && !expensesFile.fail();
}

// ---------------------------------------------------------------
// Part 3: loading (one parse function per file type)
// ---------------------------------------------------------------

// Reads a vehicle id from text and checks that this vehicle already exists in the database.
// Fuel logs, service records and expenses use it to make sure they belong to a real vehicle.
static bool parseKnownVehicleId(const Database& db, const std::string& text, int& vehicleId) {
    if (!parseNonNegativeInt(text, vehicleId)) {
        return false;
    }
    return findVehicleIndexById(db, vehicleId) != -1;
}

// Checks one line of vehicles.txt and, if it is fully valid, adds the vehicle to the database.
// Returns false (and adds nothing) if the line is damaged.
static bool parseVehicleLine(Database& db, const std::string& line) {
    std::string a[9];
    if (splitFields(line, a, 9) != 9) {
        return false;
    }

    Vehicle x = {};
    int typeNumber = 0;
    int fuelNumber = 0;

    // The id must be a real positive number that no other vehicle uses.
    if (!parseNonNegativeInt(a[0], x.id)) {
        return false;
    }
    if (x.id == 0 || x.id == std::numeric_limits<int>::max()) {
        return false;
    }
    if (findVehicleIndexById(db, x.id) != -1) {
        return false;
    }

    // Name and registration.
    if (a[1].empty()) {
        return false;
    }
    if (a[2].size() >= MAX_REG_LEN || !isValidRegistration(a[2].c_str())) {
        return false;
    }
    if (findVehicleIndexByRegistration(db, a[2].c_str()) != -1) {
        return false;
    }

    // Type and fuel type are saved as numbers; they must be inside the enum ranges.
    if (!parseNonNegativeInt(a[3], typeNumber) || typeNumber > VEHICLE_CAR) {
        return false;
    }
    if (!parseNonNegativeInt(a[4], fuelNumber) || fuelNumber > FUEL_HYBRID) {
        return false;
    }

    // Odometer and the three service intervals (an interval of 0 is not allowed).
    if (!parseNonNegativeInt(a[5], x.odometerKm)) {
        return false;
    }
    if (!parseNonNegativeInt(a[6], x.oilChangeIntervalKm) ||
        !parseNonNegativeInt(a[7], x.oilCheckIntervalKm) ||
        !parseNonNegativeInt(a[8], x.filterIntervalKm)) {
        return false;
    }
    if (x.oilChangeIntervalKm == 0 || x.oilCheckIntervalKm == 0 || x.filterIntervalKm == 0) {
        return false;
    }

    // Everything is valid: fill in the rest and store the vehicle.
    x.name = a[1];
    std::strcpy(x.registration, a[2].c_str());      // safe: the length was checked above
    x.type = static_cast<VehicleType>(typeNumber);
    x.fuelType = static_cast<FuelType>(fuelNumber);

    if (db.vehicleCount == db.vehicleCapacity) {
        growVehicles(db);
    }
    db.vehicles[db.vehicleCount] = x;
    db.vehicleCount++;

    // Keep nextVehicleId higher than every id that was loaded, so ids are never reused.
    if (x.id >= db.nextVehicleId) {
        db.nextVehicleId = x.id + 1;
    }
    return true;
}

// Checks one line of fuel_logs.txt and, if it is fully valid, adds the refuel to the database.
static bool parseFuelLine(Database& db, const std::string& line) {
    std::string a[6];
    if (splitFields(line, a, 6) != 6) {
        return false;
    }

    FuelLog x = {};
    int fullTankNumber = 0;

    if (!parseKnownVehicleId(db, a[0], x.vehicleId)) {
        return false;
    }
    if (!parseDate(a[1], x.date)) {
        return false;
    }
    if (!parseNonNegativeInt(a[2], x.odometerKm)) {
        return false;
    }
    if (!parseNonNegativeDouble(a[3], x.litres) || x.litres <= 0) {
        return false;
    }
    if (!parseNonNegativeDouble(a[4], x.pricePerLitre) || x.pricePerLitre <= 0) {
        return false;
    }
    if (!parseNonNegativeInt(a[5], fullTankNumber) || fullTankNumber > 1) {
        return false;
    }

    x.isFullTank = (fullTankNumber == 1);

    if (db.fuelLogCount == db.fuelLogCapacity) {
        growFuelLogs(db);
    }
    db.fuelLogs[db.fuelLogCount] = x;
    db.fuelLogCount++;
    return true;
}

// Checks one line of service_records.txt and, if it is fully valid, adds the record.
static bool parseServiceLine(Database& db, const std::string& line) {
    std::string a[6];
    if (splitFields(line, a, 6) != 6) {
        return false;
    }

    ServiceRecord x = {};
    int typeNumber = 0;

    if (!parseKnownVehicleId(db, a[0], x.vehicleId)) {
        return false;
    }
    if (!parseDate(a[1], x.date)) {
        return false;
    }
    if (!parseNonNegativeInt(a[2], x.odometerKm)) {
        return false;
    }
    if (!parseNonNegativeInt(a[3], typeNumber) || typeNumber >= SERVICE_TYPE_COUNT) {
        return false;
    }
    if (!parseNonNegativeDouble(a[4], x.cost)) {
        return false;
    }

    x.type = static_cast<ServiceType>(typeNumber);
    x.notes = a[5];

    if (db.serviceRecordCount == db.serviceRecordCapacity) {
        growServiceRecords(db);
    }
    db.serviceRecords[db.serviceRecordCount] = x;
    db.serviceRecordCount++;
    return true;
}

// Checks one line of expenses.txt and, if it is fully valid, adds the expense.
static bool parseExpenseLine(Database& db, const std::string& line) {
    std::string a[5];
    if (splitFields(line, a, 5) != 5) {
        return false;
    }

    Expense x = {};
    int categoryNumber = 0;

    if (!parseKnownVehicleId(db, a[0], x.vehicleId)) {
        return false;
    }
    if (!parseDate(a[1], x.date)) {
        return false;
    }
    if (!parseNonNegativeInt(a[2], categoryNumber) || categoryNumber >= EXPENSE_CATEGORY_COUNT) {
        return false;
    }
    if (!parseNonNegativeDouble(a[3], x.amount) || x.amount <= 0) {
        return false;
    }

    x.category = static_cast<ExpenseCategory>(categoryNumber);
    x.description = a[4];

    if (db.expenseCount == db.expenseCapacity) {
        growExpenses(db);
    }
    db.expenses[db.expenseCount] = x;
    db.expenseCount++;
    return true;
}

// Calls the parse function that matches the kind of file. Returns true if the line was valid.
static bool parseLine(Database& db, const std::string& line, DataFileKind kind) {
    switch (kind) {
        case KIND_VEHICLES:
            return parseVehicleLine(db, line);
        case KIND_FUEL_LOGS:
            return parseFuelLine(db, line);
        case KIND_SERVICE_RECORDS:
            return parseServiceLine(db, line);
        case KIND_EXPENSES:
            return parseExpenseLine(db, line);
    }
    return false;
}

// Reads one data file line by line. Every damaged line is skipped and counted in skippedLines.
// A missing file is fine (first run): nothing is loaded and true is returned.
// Returns false only if the file exists but a read error happened.
static bool loadOneFile(Database& db, const std::string& path, DataFileKind kind,
                        int& skippedLines) {
    std::ifstream in(path);
    if (!in) {
        // A missing file is fine; a file that exists but cannot be opened is a failure.
        std::error_code error;
        bool exists = std::filesystem::exists(path, error);
        return !error && !exists;
    }

    std::string line;
    while (std::getline(in, line)) {
        // A file written on Windows ends lines with "\r\n"; remove the leftover '\r'.
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        // Blank lines are ignored without being counted as damaged.
        if (!line.empty() && !parseLine(db, line, kind)) {
            skippedLines++;
        }
    }
    return !in.bad();
}

// Empties the database and loads the four data files from 'folder'.
// skippedLines receives how many damaged lines were ignored.
// Returns false if any file could not be read properly.
bool loadDatabase(Database& db, const std::string& folder, int& skippedLines) {
    skippedLines = 0;
    db.vehicleCount = 0;
    db.fuelLogCount = 0;
    db.serviceRecordCount = 0;
    db.expenseCount = 0;
    db.nextVehicleId = 1;

    // The vehicles must be loaded first: the other files only accept known vehicle ids.
    bool vehiclesOk = loadOneFile(db, pathFor(folder, "vehicles.txt"), KIND_VEHICLES, skippedLines);
    bool fuelOk = loadOneFile(db, pathFor(folder, "fuel_logs.txt"), KIND_FUEL_LOGS, skippedLines);
    bool serviceOk = loadOneFile(db, pathFor(folder, "service_records.txt"),
                                 KIND_SERVICE_RECORDS, skippedLines);
    bool expensesOk = loadOneFile(db, pathFor(folder, "expenses.txt"), KIND_EXPENSES, skippedLines);

    sortFuelLogsByDate(db);
    return vehiclesOk && fuelOk && serviceOk && expensesOk;
}

// ---------------------------------------------------------------
// Part 4: exporting a text report
// ---------------------------------------------------------------

// Writes the report title, the vehicle name and its odometer.
static void writeReportHeader(std::ofstream& out, const Vehicle& v) {
    out << "Vehicle Care Manager\n" << v.name << " (" << v.registration << ")\n"
        << "Odometer: " << v.odometerKm << " km\n";
}

// Writes the average mileage and the fuel cost per km (or "insufficient data").
// These numbers are printed with the stream's default number format, so call this BEFORE
// writeCostSection, which switches the stream to 2 decimal places.
static void writeMileageLines(std::ofstream& out, const Database& db, int vehicleId) {
    double mileage = 0.0;
    double cost = 0.0;

    if (calcAverageMileage(db, vehicleId, mileage)) {
        out << "Mileage: " << mileage << " km/l\n";
    } else {
        out << "Mileage: insufficient data\n";
    }
    if (calcFuelCostPerKm(db, vehicleId, cost)) {
        out << "Fuel cost: Rs " << cost << "/km\n";
    }
}

// Writes the costs of this week/month and of the previous one, one line per category.
static void writeCostSection(std::ofstream& out, const Database& db, int vehicleId,
                             PeriodType type, const Date& today) {
    if (type == PERIOD_WEEK) {
        out << "\nWeekly costs\n";
    } else {
        out << "\nMonthly costs\n";
    }

    // matrix[0] = current period, matrix[1] = previous period; one column per category.
    double matrix[MAX_PERIODS][EXPENSE_CATEGORY_COUNT] = {};
    buildCostMatrix(db, vehicleId, type, today, 2, matrix);

    out << std::fixed << std::setprecision(2);      // money with 2 decimals from here on
    for (int col = 0; col < EXPENSE_CATEGORY_COUNT; ++col) {
        out << categoryName(static_cast<ExpenseCategory>(col)) << ": Rs " << matrix[0][col]
            << " (previous " << matrix[1][col] << ")\n";
    }
    out << "Total: Rs " << rowTotal(matrix, 0) << "\n";
}

// Writes every maintenance item that is due soon or overdue ("No alerts" if there are none).
static void writeAlertSection(std::ofstream& out, const Database& db, const Vehicle& v) {
    out << "\nMaintenance alerts\n";

    bool foundAlert = false;
    for (int i = 0; i < SERVICE_TYPE_COUNT; ++i) {
        ServiceType type = static_cast<ServiceType>(i);
        int remaining = kmUntilDue(db, v, type);

        if (getAlertLevel(remaining) == ALERT_OK) {
            continue;       // nothing to report for this service
        }
        foundAlert = true;
        out << serviceTypeName(type) << ": " << remaining << " km remaining\n";
    }

    if (!foundAlert) {
        out << "No alerts\n";
    }
}

// Writes a short text report of one vehicle to 'filePath'.
// Returns false if the vehicle does not exist or the file could not be written.
bool exportSummaryReport(const Database& db, int vehicleId, const std::string& filePath) {
    int index = findVehicleIndexById(db, vehicleId);
    if (index < 0) {
        return false;
    }
    std::ofstream out(filePath);
    if (!out) {
        return false;
    }

    const Vehicle& v = db.vehicles[index];
    Date today = getTodayDate();

    writeReportHeader(out, v);
    writeMileageLines(out, db, vehicleId);
    writeCostSection(out, db, vehicleId, PERIOD_WEEK, today);
    writeCostSection(out, db, vehicleId, PERIOD_MONTH, today);
    writeAlertSection(out, db, v);

    out.close();
    return !out.fail();
}
