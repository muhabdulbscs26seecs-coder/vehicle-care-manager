// vehicles.cpp - M2: Vehicle manager and database memory. Owner: Aliyan Ahmed.
// No cin / cout in this file: functions take values, return values, and ui.cpp prints.

#include <cctype>
#include <cstring>
#include "vehicles.h"

// ---------------------------------------------------------------
// Part 1: database memory (new / delete[])
// ---------------------------------------------------------------

// Allocates each dynamic array with INITIAL_CAPACITY slots and sets all counts to 0.
void initDatabase(Database& db) {
    db.vehicles = new Vehicle[INITIAL_CAPACITY]();
    db.vehicleCount = 0;
    db.vehicleCapacity = INITIAL_CAPACITY;

    db.fuelLogs = new FuelLog[INITIAL_CAPACITY]();
    db.fuelLogCount = 0;
    db.fuelLogCapacity = INITIAL_CAPACITY;

    db.serviceRecords = new ServiceRecord[INITIAL_CAPACITY]();
    db.serviceRecordCount = 0;
    db.serviceRecordCapacity = INITIAL_CAPACITY;

    db.expenses = new Expense[INITIAL_CAPACITY]();
    db.expenseCount = 0;
    db.expenseCapacity = INITIAL_CAPACITY;

    db.nextVehicleId = 1;
}

// Frees every dynamic array and resets the database to an empty state.
void freeDatabase(Database& db) {
    delete[] db.vehicles;
    db.vehicles = nullptr;
    db.vehicleCount = 0;
    db.vehicleCapacity = 0;

    delete[] db.fuelLogs;
    db.fuelLogs = nullptr;
    db.fuelLogCount = 0;
    db.fuelLogCapacity = 0;

    delete[] db.serviceRecords;
    db.serviceRecords = nullptr;
    db.serviceRecordCount = 0;
    db.serviceRecordCapacity = 0;

    delete[] db.expenses;
    db.expenses = nullptr;
    db.expenseCount = 0;
    db.expenseCapacity = 0;

    db.nextVehicleId = 1;
}

// ---------------------------------------------------------------
// Part 2: growing the arrays (shared with M3, M4 and M5 owners)
// ---------------------------------------------------------------

// Returns the new capacity: double the old one, or INITIAL_CAPACITY if the array was empty.
static int nextCapacity(int currentCapacity) {
    return (currentCapacity > 0) ? currentCapacity * 2 : INITIAL_CAPACITY;
}

// Doubles the vehicle array, copies every stored vehicle, then frees the old block.
void growVehicles(Database& db) {
    int newCapacity = nextCapacity(db.vehicleCapacity);
    Vehicle* bigger = new Vehicle[newCapacity]();
    for (int i = 0; i < db.vehicleCount; i++) {
        bigger[i] = db.vehicles[i];
    }
    delete[] db.vehicles;
    db.vehicles = bigger;
    db.vehicleCapacity = newCapacity;
}

// Doubles the fuel log array, copies every stored log, then frees the old block.
void growFuelLogs(Database& db) {
    int newCapacity = nextCapacity(db.fuelLogCapacity);
    FuelLog* bigger = new FuelLog[newCapacity]();
    for (int i = 0; i < db.fuelLogCount; i++) {
        bigger[i] = db.fuelLogs[i];
    }
    delete[] db.fuelLogs;
    db.fuelLogs = bigger;
    db.fuelLogCapacity = newCapacity;
}

// Doubles the service record array, copies every stored record, then frees the old block.
void growServiceRecords(Database& db) {
    int newCapacity = nextCapacity(db.serviceRecordCapacity);
    ServiceRecord* bigger = new ServiceRecord[newCapacity]();
    for (int i = 0; i < db.serviceRecordCount; i++) {
        bigger[i] = db.serviceRecords[i];
    }
    delete[] db.serviceRecords;
    db.serviceRecords = bigger;
    db.serviceRecordCapacity = newCapacity;
}

// Doubles the expense array, copies every stored expense, then frees the old block.
void growExpenses(Database& db) {
    int newCapacity = nextCapacity(db.expenseCapacity);
    Expense* bigger = new Expense[newCapacity]();
    for (int i = 0; i < db.expenseCount; i++) {
        bigger[i] = db.expenses[i];
    }
    delete[] db.expenses;
    db.expenses = bigger;
    db.expenseCapacity = newCapacity;
}

// ---------------------------------------------------------------
// Part 3: searching, sorting and checking vehicle data
// ---------------------------------------------------------------

// Returns true if the registration is 1 to MAX_REG_LEN-1 characters long, all letters, digits or '-'.
bool isValidRegistration(const char* registration) {
    if (registration == nullptr) {
        return false;
    }
    int length = 0;
    while (length < MAX_REG_LEN && registration[length] != '\0') {
        length++;
    }
    if (length == 0 || length >= MAX_REG_LEN) {
        return false;
    }
    for (int i = 0; i < length; i++) {
        char letter = registration[i];
        bool isAllowed = (std::isalnum(static_cast<unsigned char>(letter)) != 0) || letter == '-';
        if (!isAllowed) {
            return false;
        }
    }
    return true;
}

// Compares two registration strings ignoring letter case. Both must be null-terminated within MAX_REG_LEN.
static bool sameRegistrationIgnoreCase(const char* first, const char* second) {
    for (int i = 0; i < MAX_REG_LEN; i++) {
        int firstLetter = std::tolower(static_cast<unsigned char>(first[i]));
        int secondLetter = std::tolower(static_cast<unsigned char>(second[i]));
        if (firstLetter != secondLetter) {
            return false;
        }
        if (first[i] == '\0') {
            return true;
        }
    }
    return true;
}

// Linear search, because sortVehiclesByName reorders the array, so the ids are no longer in order.
int findVehicleIndexById(const Database& db, int vehicleId) {
    for (int i = 0; i < db.vehicleCount; i++) {
        if (db.vehicles[i].id == vehicleId) {
            return i;
        }
    }
    return -1;
}

// Returns the index of the vehicle with this registration (case-insensitive), or -1.
int findVehicleIndexByRegistration(const Database& db, const char* registration) {
    if (!isValidRegistration(registration)) {
        return -1;
    }
    for (int i = 0; i < db.vehicleCount; i++) {
        if (sameRegistrationIgnoreCase(db.vehicles[i].registration, registration)) {
            return i;
        }
    }
    return -1;
}

// Selection sort of the vehicles by name, A to Z.
void sortVehiclesByName(Database& db) {
    for (int i = 0; i < db.vehicleCount - 1; i++) {
        int smallest = i;
        for (int j = i + 1; j < db.vehicleCount; j++) {
            if (db.vehicles[j].name < db.vehicles[smallest].name) {
                smallest = j;
            }
        }
        if (smallest != i) {
            Vehicle temp = db.vehicles[i];
            db.vehicles[i] = db.vehicles[smallest];
            db.vehicles[smallest] = temp;
        }
    }
}

// Raises the stored odometer if the new reading is higher. It never lowers it.
void updateOdometer(Database& db, int vehicleId, int odometerKm) {
    int index = findVehicleIndexById(db, vehicleId);
    if (index == -1) {
        return;
    }
    if (odometerKm > db.vehicles[index].odometerKm) {
        db.vehicles[index].odometerKm = odometerKm;
    }
}