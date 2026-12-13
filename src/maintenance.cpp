// maintenance.cpp - M4. Owner: Muhammad Abdullah.
#include "maintenance.h"
#include "vehicles.h"
#include "datetime_utils.h"

bool addServiceRecord(Database& db, const ServiceRecord& newRecord) {
    // TODO: validate, grow if full, append, update the vehicle odometer
    return false;
}

int lastServiceOdometer(const Database& db, int vehicleId, ServiceType type) {
    // TODO: loop over records, keep the highest odometer for this vehicle and type; -1 if none
    return -1;
}

bool lastServiceDate(const Database& db, int vehicleId, ServiceType type, Date& result) {
    // TODO: date of the latest matching record
    return false;
}

int intervalFor(const Vehicle& vehicle, ServiceType type) {
    // TODO: switch on type, return the matching interval field
    return 0;
}

int kmUntilDue(const Database& db, const Vehicle& vehicle, ServiceType type) {
    // TODO: (last odometer + interval) - vehicle.odometerKm
    return 0;
}

AlertLevel getAlertLevel(int kmRemaining) {
    // TODO: below 0 overdue, up to DUE_SOON_KM due soon, otherwise ok
    return ALERT_OK;
}

int buildAlerts(const Database& db, Alert alerts[], int maxAlerts) {
    // TODO: nested loops over vehicles and service types, store non-OK results
    return 0;
}

const char* serviceTypeName(ServiceType type) {
    // TODO: switch returning "Oil change", "Oil level check", "Filter change"
    return "";
}

bool predictDueDate(const Database& db, int vehicleId, ServiceType type, Date& result) {
    // STRETCH: average km per day from the logs, then addDays
    return false;
}
