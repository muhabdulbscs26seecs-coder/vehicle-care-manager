#include "storage.h"
#include "vehicles.h"
#include "datetime_utils.h"
#include "fuel.h"
#include "maintenance.h"
#include "analytics.h"
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <cmath>
#include <functional>

namespace {
std::string pathFor(const std::string& folder, const char* name) {
    return (std::filesystem::path(folder) / name).string();
}

bool validText(const std::string& s) {
    return s.find_first_of("|\r\n") == std::string::npos;
}

bool integer(const std::string& s, int& value) {
    try {
        std::size_t used = 0;
        long long n = std::stoll(s, &used);
        if (used != s.size() || n < 0 || n > std::numeric_limits<int>::max()) return false;
        value = static_cast<int>(n);
        return true;
    } catch (...) { return false; }
}

bool decimal(const std::string& s, double& value) {
    try {
        std::size_t used = 0;
        double n = std::stod(s, &used);
        if (used != s.size() || !std::isfinite(n) || n < 0) return false;
        value = n;
        return true;
    } catch (...) { return false; }
}

bool readFile(const std::string& path, const std::function<bool(const std::string&)>& parse,
              int& skipped) {
    std::error_code ec;
    bool exists = std::filesystem::exists(path, ec);
    if (ec) return false;
    if (!exists) return true;
    std::ifstream in(path);
    if (!in) return false;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty() && !parse(line)) ++skipped;
    }
    return !in.bad();
}
}

int splitFields(const std::string& line, std::string fields[], int maxFields) {
    if (maxFields <= 0) return 0;
    int count = 0;
    std::size_t start = 0;
    while (count < maxFields) {
        std::size_t end = line.find(FIELD_SEPARATOR, start);
        fields[count++] = line.substr(start, end == std::string::npos ? end : end - start);
        if (end == std::string::npos) return count;
        start = end + 1;
    }
    return -1;
}

bool saveDatabase(const Database& db, const std::string& folder) {
    // Reject unrepresentable text before opening any output files.
    for (int i = 0; i < db.vehicleCount; ++i)
        if (!validText(db.vehicles[i].name) || !validText(db.vehicles[i].registration)) return false;
    for (int i = 0; i < db.serviceRecordCount; ++i)
        if (!validText(db.serviceRecords[i].notes)) return false;
    for (int i = 0; i < db.expenseCount; ++i)
        if (!validText(db.expenses[i].description)) return false;
    std::error_code ec;
    if (!folder.empty()) std::filesystem::create_directories(folder, ec);
    if (ec) return false;
    std::ofstream v(pathFor(folder, "vehicles.txt"));
    std::ofstream f(pathFor(folder, "fuel_logs.txt"));
    std::ofstream s(pathFor(folder, "service_records.txt"));
    std::ofstream e(pathFor(folder, "expenses.txt"));
    if (!v || !f || !s || !e) return false;
    f << std::setprecision(std::numeric_limits<double>::max_digits10);
    s << std::setprecision(std::numeric_limits<double>::max_digits10);
    e << std::setprecision(std::numeric_limits<double>::max_digits10);
    const char sep = FIELD_SEPARATOR;
    for (int i = 0; i < db.vehicleCount; ++i) {
        const Vehicle& x = db.vehicles[i];
        v << x.id << sep << x.name << sep << x.registration << sep << x.type << sep << x.fuelType
          << sep << x.odometerKm << sep << x.oilChangeIntervalKm << sep << x.oilCheckIntervalKm
          << sep << x.filterIntervalKm << '\n';
    }
    for (int i = 0; i < db.fuelLogCount; ++i) {
        const FuelLog& x = db.fuelLogs[i];
        f << x.vehicleId << sep << dateToString(x.date) << sep << x.odometerKm << sep << x.litres
          << sep << x.pricePerLitre << sep << (x.isFullTank ? 1 : 0) << '\n';
    }
    for (int i = 0; i < db.serviceRecordCount; ++i) {
        const ServiceRecord& x = db.serviceRecords[i];
        s << x.vehicleId << sep << dateToString(x.date) << sep << x.odometerKm << sep << x.type
          << sep << x.cost << sep << x.notes << '\n';
    }
    for (int i = 0; i < db.expenseCount; ++i) {
        const Expense& x = db.expenses[i];
        e << x.vehicleId << sep << dateToString(x.date) << sep << x.category << sep << x.amount
          << sep << x.description << '\n';
    }
    v.close(); f.close(); s.close(); e.close();
    return !v.fail() && !f.fail() && !s.fail() && !e.fail();
}

bool loadDatabase(Database& db, const std::string& folder, int& skippedLines) {
    skippedLines = 0;
    db.vehicleCount = db.fuelLogCount = db.serviceRecordCount = db.expenseCount = 0;
    db.nextVehicleId = 1;
    bool ok = readFile(pathFor(folder, "vehicles.txt"), [&](const std::string& line) {
        std::string a[9];
        Vehicle x = {};
        int type, fuel;
        if (splitFields(line, a, 9) != 9 || !integer(a[0], x.id) || x.id == 0 ||
            x.id == std::numeric_limits<int>::max() || a[1].empty() ||
            a[2].size() >= MAX_REG_LEN || !isValidRegistration(a[2].c_str()) ||
            !integer(a[3], type) || type > VEHICLE_CAR ||
            !integer(a[4], fuel) || fuel > FUEL_HYBRID ||
            !integer(a[5], x.odometerKm) || !integer(a[6], x.oilChangeIntervalKm) ||
            !integer(a[7], x.oilCheckIntervalKm) || !integer(a[8], x.filterIntervalKm) ||
            !x.oilChangeIntervalKm || !x.oilCheckIntervalKm || !x.filterIntervalKm ||
            findVehicleIndexById(db, x.id) != -1 ||
            findVehicleIndexByRegistration(db, a[2].c_str()) != -1) return false;
        x.name = a[1];
        std::strcpy(x.registration, a[2].c_str());
        x.type = static_cast<VehicleType>(type);
        x.fuelType = static_cast<FuelType>(fuel);
        if (db.vehicleCount == db.vehicleCapacity) growVehicles(db);
        db.vehicles[db.vehicleCount++] = x;
        if (x.id >= db.nextVehicleId) db.nextVehicleId = x.id + 1;
        return true;
    }, skippedLines);
    bool loaded = readFile(pathFor(folder, "fuel_logs.txt"), [&](const std::string& line) {
        std::string a[6];
        FuelLog x = {};
        int full;
        if (splitFields(line, a, 6) != 6 || !integer(a[0], x.vehicleId) ||
            findVehicleIndexById(db, x.vehicleId) == -1 || !parseDate(a[1], x.date) ||
            !integer(a[2], x.odometerKm) || !decimal(a[3], x.litres) || x.litres <= 0 ||
            !decimal(a[4], x.pricePerLitre) || x.pricePerLitre <= 0 ||
            !integer(a[5], full) || full > 1) return false;
        x.isFullTank = full == 1;
        if (db.fuelLogCount == db.fuelLogCapacity) growFuelLogs(db);
        db.fuelLogs[db.fuelLogCount++] = x;
        return true;
    }, skippedLines);
    ok = ok && loaded;
    loaded = readFile(pathFor(folder, "service_records.txt"), [&](const std::string& line) {
        std::string a[6];
        ServiceRecord x = {};
        int type;
        if (splitFields(line, a, 6) != 6 || !integer(a[0], x.vehicleId) ||
            findVehicleIndexById(db, x.vehicleId) == -1 || !parseDate(a[1], x.date) ||
            !integer(a[2], x.odometerKm) || !integer(a[3], type) || type >= SERVICE_TYPE_COUNT ||
            !decimal(a[4], x.cost)) return false;
        x.type = static_cast<ServiceType>(type);
        x.notes = a[5];
        if (db.serviceRecordCount == db.serviceRecordCapacity) growServiceRecords(db);
        db.serviceRecords[db.serviceRecordCount++] = x;
        return true;
    }, skippedLines);
    ok = ok && loaded;
    loaded = readFile(pathFor(folder, "expenses.txt"), [&](const std::string& line) {
        std::string a[5];
        Expense x = {};
        int category;
        if (splitFields(line, a, 5) != 5 || !integer(a[0], x.vehicleId) ||
            findVehicleIndexById(db, x.vehicleId) == -1 || !parseDate(a[1], x.date) ||
            !integer(a[2], category) || category >= EXPENSE_CATEGORY_COUNT ||
            !decimal(a[3], x.amount) || x.amount <= 0) return false;
        x.category = static_cast<ExpenseCategory>(category);
        x.description = a[4];
        if (db.expenseCount == db.expenseCapacity) growExpenses(db);
        db.expenses[db.expenseCount++] = x;
        return true;
    }, skippedLines);
    sortFuelLogsByDate(db);
    return ok && loaded;
}

bool exportSummaryReport(const Database& db, int vehicleId, const std::string& filePath) {
    int index = findVehicleIndexById(db, vehicleId);
    if (index < 0) return false;
    std::ofstream out(filePath);
    if (!out) return false;
    const Vehicle& v = db.vehicles[index];
    out << "Vehicle Care Manager\n" << v.name << " (" << v.registration << ")\n"
        << "Odometer: " << v.odometerKm << " km\n";
    double mileage, cost;
    if (calcAverageMileage(db, vehicleId, mileage)) out << "Mileage: " << mileage << " km/l\n";
    else out << "Mileage: insufficient data\n";
    if (calcFuelCostPerKm(db, vehicleId, cost)) out << "Fuel cost: Rs " << cost << "/km\n";
    Date today = getTodayDate();
    for (PeriodType type : {PERIOD_WEEK, PERIOD_MONTH}) {
        out << (type == PERIOD_WEEK ? "\nWeekly costs\n" : "\nMonthly costs\n");
        double matrix[MAX_PERIODS][EXPENSE_CATEGORY_COUNT] = {};
        buildCostMatrix(db, vehicleId, type, today, 2, matrix);
        for (int col = 0; col < EXPENSE_CATEGORY_COUNT; ++col) {
            out << categoryName(static_cast<ExpenseCategory>(col)) << ": Rs " << std::fixed
                << std::setprecision(2) << matrix[0][col] << " (previous " << matrix[1][col] << ")\n";
        }
        out << "Total: Rs " << rowTotal(matrix, 0) << "\n";
    }
    out << "\nMaintenance alerts\n";
    bool found = false;
    for (int i = 0; i < SERVICE_TYPE_COUNT; ++i) {
        ServiceType type = static_cast<ServiceType>(i);
        int remaining = kmUntilDue(db, v, type);
        if (getAlertLevel(remaining) == ALERT_OK) continue;
        found = true;
        out << serviceTypeName(type) << ": " << remaining << " km remaining\n";
    }
    if (!found) out << "No alerts\n";
    out.close();
    return !out.fail();
}
