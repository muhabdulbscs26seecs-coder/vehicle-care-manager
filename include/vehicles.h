// vehicles.h - M2: Vehicle manager and the Database memory. Owner: Aliyan Ahmed.
// No cin / cout in this module: return values and let ui.cpp print them.

#ifndef VEHICLES_H
#define VEHICLES_H

#include "types.h"

// ----- database memory (new / delete[]) -----
void initDatabase(Database& db);        // allocate INITIAL_CAPACITY for every array
void freeDatabase(Database& db);        // delete[] everything, set pointers to nullptr

// ----- vehicle records -----
int  addVehicle(Database& db, const Vehicle& newVehicle);   // returns the new id, or -1 if invalid
bool editVehicle(Database& db, int vehicleId, const Vehicle& updated);
bool removeVehicle(Database& db, int vehicleId);

int  findVehicleIndexById(const Database& db, int vehicleId);                 // -1 if not found
int  findVehicleIndexByRegistration(const Database& db, const char* registration); // case-insensitive
void sortVehiclesByName(Database& db);

bool isValidRegistration(const char* registration);   // length, allowed characters
void updateOdometer(Database& db, int vehicleId, int odometerKm);  // only ever increases

// ----- growing the arrays (shared with M3, M4, M5 owners' records) -----
// Doubles the capacity of the named array, copies the old data, frees the old block.
void growVehicles(Database& db);
void growFuelLogs(Database& db);
void growServiceRecords(Database& db);
void growExpenses(Database& db);

#endif
