// fuel.cpp - M3. Owner: Aliyan Ahmed.
#include "fuel.h"
#include "vehicles.h"
#include "datetime_utils.h"

bool addFuelLog(Database& db, const FuelLog& newLog) {
    // TODO: validate, check odometer is not lower than the last log, grow if full,
    //       append, call updateOdometer
    return false;
}

void sortFuelLogsByDate(Database& db) {
    // TODO: sort by date using compareDates
}

int findFuelLogByDate(const FuelLog logs[], int low, int high, const Date& target) {
    // TODO: RECURSIVE binary search (call itself on the left or right half)
    return -1;
}

bool calcAverageMileage(const Database& db, int vehicleId, double& kmPerLitre) {
    // TODO: full-to-full method, see fuel.h
    return false;
}

bool calcFuelCostPerKm(const Database& db, int vehicleId, double& rsPerKm) {
    // TODO: total fuel cost / distance between first and last log
    return false;
}

double fuelLogCost(const FuelLog& log) {
    return log.litres * log.pricePerLitre;
}
