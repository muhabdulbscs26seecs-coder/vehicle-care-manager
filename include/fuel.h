// fuel.h - M3: Refuel log and mileage. Owner: Aliyan Ahmed.
// No cin / cout here.

#ifndef FUEL_H
#define FUEL_H

#include "types.h"

// Adds a refuel entry. Rejects: unknown vehicle, litres <= 0, price <= 0,
// invalid date, or odometer lower than the previous reading for that vehicle.
bool addFuelLog(Database& db, const FuelLog& newLog);

void sortFuelLogsByDate(Database& db);   // sorting (bubble / selection / insertion)

// RECURSIVE binary search over logs sorted by date.
// Returns the index of the first log on 'target', or -1.
int  findFuelLogByDate(const FuelLog logs[], int low, int high, const Date& target);

// Full-to-full method: distance between two full-tank fills divided by the
// litres added since the first of them (including partial fills in between).
// Returns false if the vehicle has fewer than two full-tank fills.
bool calcAverageMileage(const Database& db, int vehicleId, double& kmPerLitre);

// Total fuel spend divided by distance covered between first and last log.
bool calcFuelCostPerKm(const Database& db, int vehicleId, double& rsPerKm);

double fuelLogCost(const FuelLog& log);  // litres * pricePerLitre

#endif
