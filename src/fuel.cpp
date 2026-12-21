// fuel.cpp - M3: Refuel log and mileage. Owner: Aliyan Ahmed.
// No cin / cout in this file: functions take values, return values, and ui.cpp prints.

#include "fuel.h"
#include "vehicles.h"
#include "datetime_utils.h"

// ---------------------------------------------------------------
// Part 1: adding a refuel entry
// ---------------------------------------------------------------

// Checks the values of one refuel entry (date, litres, price, odometer). Does not look at the vehicle.
static bool hasValidFuelValues(const FuelLog& log) {
    if (!isValidDate(log.date)) {
        return false;
    }
    if (log.litres <= 0.0) {
        return false;
    }
    if (log.pricePerLitre <= 0.0) {
        return false;
    }
    if (log.odometerKm < 0) {
        return false;
    }
    return true;
}

// Inserts a log into the array at the right place so the array stays sorted by date.
// The array must have a free slot. A new log goes AFTER older logs with the same date.
static void insertLogInDateOrder(Database& db, const FuelLog& newLog) {
    // Put the new log at the end, then move it left while the log before it is later.
    int position = db.fuelLogCount;
    db.fuelLogCount++;
    while (position > 0 && compareDates(db.fuelLogs[position - 1].date, newLog.date) > 0) {
        db.fuelLogs[position] = db.fuelLogs[position - 1];
        position--;
    }
    db.fuelLogs[position] = newLog;
}

// Adds a refuel entry and keeps the whole log array sorted by date.
// Rejects: unknown vehicle, invalid date, litres or price not above 0, and an odometer
// lower than the vehicle's latest known reading. Returns true when the log is stored.
bool addFuelLog(Database& db, const FuelLog& newLog) {
    int vehicleIndex = findVehicleIndexById(db, newLog.vehicleId);
    if (vehicleIndex == -1) {
        return false;
    }
    if (!hasValidFuelValues(newLog)) {
        return false;
    }
    if (newLog.odometerKm < db.vehicles[vehicleIndex].odometerKm) {
        return false;
    }
    if (db.fuelLogCount == db.fuelLogCapacity) {
        growFuelLogs(db);
    }

    insertLogInDateOrder(db, newLog);
    updateOdometer(db, newLog.vehicleId, newLog.odometerKm);
    return true;
}


// ---------------------------------------------------------------
// Part 2: sorting and recursive search by date
// ---------------------------------------------------------------

// Insertion sort of all refuel logs by date, oldest first. Equal dates keep their order.
void sortFuelLogsByDate(Database& db) {
    for (int i = 1; i < db.fuelLogCount; i++) {
        FuelLog current = db.fuelLogs[i];
        int j = i - 1;
        while (j >= 0 && compareDates(db.fuelLogs[j].date, current.date) > 0) {
            db.fuelLogs[j + 1] = db.fuelLogs[j];
            j--;
        }
        db.fuelLogs[j + 1] = current;
    }
}

// RECURSIVE binary search over logs sorted by date. low and high are inclusive indexes
// (the caller passes 0 and count - 1). Returns the index of the FIRST log on 'target', or -1.
int findFuelLogByDate(const FuelLog logs[], int low, int high, const Date& target) {
    if (low > high) {
        return -1;
    }
    int middle = low + (high - low) / 2;
    int comparison = compareDates(logs[middle].date, target);
    if (comparison > 0) {
        return findFuelLogByDate(logs, low, middle - 1, target);
    }
    if (comparison < 0) {
        return findFuelLogByDate(logs, middle + 1, high, target);
    }
    // Same date: look left for an earlier match. If there is none, this one is the first.
    int leftMatch = findFuelLogByDate(logs, low, middle - 1, target);
    if (leftMatch != -1) {
        return leftMatch;
    }
    return middle;
}


// ---------------------------------------------------------------
// Part 3: average mileage (full-to-full method) and cost per kilometre
// ---------------------------------------------------------------

// Finds the first and the last log of one vehicle in the (date-sorted) log array.
// If onlyFullTank is true, logs that were not a full-tank fill are ignored.
// firstIndex and lastIndex are set to -1 when the vehicle has no matching log.
static void findFirstAndLastLog(const Database& db, int vehicleId, bool onlyFullTank,
                                int& firstIndex, int& lastIndex) {
    firstIndex = -1;
    lastIndex = -1;

    for (int i = 0; i < db.fuelLogCount; i++) {
        const FuelLog& log = db.fuelLogs[i];
        if (log.vehicleId != vehicleId) {
            continue;
        }
        if (onlyFullTank && !log.isFullTank) {
            continue;
        }
        if (firstIndex == -1) {
            firstIndex = i;
        }
        lastIndex = i;
    }
}

// Average km per litre for one vehicle, from its first full-tank fill to its last one.
// Distance = last full odometer - first full odometer. Litres = everything added after the
// first full fill, up to and including the last full fill (partial fills included).
// Returns false if the vehicle has fewer than two full-tank fills.
bool calcAverageMileage(const Database& db, int vehicleId, double& kmPerLitre) {
    int firstFull = -1;
    int lastFull = -1;
    findFirstAndLastLog(db, vehicleId, true, firstFull, lastFull);

    if (firstFull == -1 || firstFull == lastFull) {
        return false;
    }

    int distanceKm = db.fuelLogs[lastFull].odometerKm - db.fuelLogs[firstFull].odometerKm;
    double litresAdded = 0.0;
    for (int i = firstFull + 1; i <= lastFull; i++) {
        if (db.fuelLogs[i].vehicleId == vehicleId) {
            litresAdded += db.fuelLogs[i].litres;
        }
    }
    if (distanceKm <= 0 || litresAdded <= 0.0) {
        return false;
    }
    kmPerLitre = distanceKm / litresAdded;
    return true;
}

// Total fuel spend of one vehicle divided by the distance between its first and last log.
// Returns false if the vehicle has fewer than two logs or the distance is not above 0.
bool calcFuelCostPerKm(const Database& db, int vehicleId, double& rsPerKm) {
    int firstIndex = -1;
    int lastIndex = -1;
    findFirstAndLastLog(db, vehicleId, false, firstIndex, lastIndex);

    if (firstIndex == -1 || firstIndex == lastIndex) {
        return false;
    }

    double totalCost = 0.0;
    for (int i = 0; i < db.fuelLogCount; i++) {
        if (db.fuelLogs[i].vehicleId == vehicleId) {
            totalCost += fuelLogCost(db.fuelLogs[i]);
        }
    }

    int distanceKm = db.fuelLogs[lastIndex].odometerKm - db.fuelLogs[firstIndex].odometerKm;
    if (distanceKm <= 0) {
        return false;
    }
    rsPerKm = totalCost / distanceKm;
    return true;
}

// Cost of one refuel entry: litres times price per litre.
double fuelLogCost(const FuelLog& log) {
    return log.litres * log.pricePerLitre;
}
