// vehicles.cpp - M2. Owner: Aliyan Ahmed.
#include <cstring>
#include "vehicles.h"

void initDatabase(Database& db) {
    // TODO: new[] each array with INITIAL_CAPACITY, set counts to 0, nextVehicleId = 1
}

void freeDatabase(Database& db) {
    // TODO: delete[] each array, set pointers to nullptr, counts and capacities to 0
}

int addVehicle(Database& db, const Vehicle& newVehicle) {
    // TODO: validate, grow if full, assign id = nextVehicleId++, copy in
    return -1;
}

bool editVehicle(Database& db, int vehicleId, const Vehicle& updated) {
    // TODO: find index, keep the same id, overwrite fields
    return false;
}

bool removeVehicle(Database& db, int vehicleId) {
    // TODO: shift later vehicles left; decide what happens to this vehicle's logs
    return false;
}

int findVehicleIndexById(const Database& db, int vehicleId) {
    // TODO: ids increase, so a search works
    return -1;
}

int findVehicleIndexByRegistration(const Database& db, const char* registration) {
    // TODO: compare ignoring case (loop with tolower)
    return -1;
}

void sortVehiclesByName(Database& db) {
    // TODO: simple sort on name
}

bool isValidRegistration(const char* registration) {
    // TODO: non-empty, shorter than MAX_REG_LEN, letters / digits / '-' only
    return false;
}

void updateOdometer(Database& db, int vehicleId, int odometerKm) {
    // TODO: only raise odometerKm, never lower it
}

void growVehicles(Database& db) {
    // TODO: new array of double capacity, copy, delete[] old, update pointer and capacity
}

void growFuelLogs(Database& db) {
    // TODO: same pattern
}

void growServiceRecords(Database& db) {
    // TODO: same pattern
}

void growExpenses(Database& db) {
    // TODO: same pattern
}
