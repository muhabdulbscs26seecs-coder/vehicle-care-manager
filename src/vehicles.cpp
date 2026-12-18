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