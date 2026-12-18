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

    // Put the new log at the end, then move it left while the log before it is later.
    int position = db.fuelLogCount;
    db.fuelLogs[position] = newLog;
    db.fuelLogCount++;
    while (position > 0 && compareDates(db.fuelLogs[position - 1].date, newLog.date) > 0) {
        db.fuelLogs[position] = db.fuelLogs[position - 1];
        position--;
    }
    db.fuelLogs[position] = newLog;

    updateOdometer(db, newLog.vehicleId, newLog.odometerKm);
    return true;
}