// maintenance.cpp - M4: Maintenance records and alerts. Owner: Ch M. Arham Imran.
// No cin / cout in this file: functions take values, return values, and ui.cpp prints.

#include <cmath>
#include "maintenance.h"
#include "vehicles.h"
#include "datetime_utils.h"

// The prediction gives up if the next service is more than 100 years away.
const int MAX_PREDICT_DAYS = 36500;

// ---------------------------------------------------------------
// Part 1: adding a service record
// ---------------------------------------------------------------

// Returns true if the service type is one of the values of the ServiceType enum.
static bool isValidServiceType(ServiceType type) {
    int value = static_cast<int>(type);
    return value >= SERVICE_OIL_CHANGE && value < SERVICE_TYPE_COUNT;
}

// Checks the values of one service record (date, type, odometer, cost, notes).
// Does not look at the vehicle.
static bool hasValidServiceValues(const ServiceRecord& record) {
    if (!isValidDate(record.date)) {
        return false;
    }
    if (!isValidServiceType(record.type)) {
        return false;
    }
    if (record.odometerKm < 0) {
        return false;
    }
    if (!(record.cost >= 0.0)) {        // also rejects a "not a number" cost
        return false;
    }

    // '|' separates the fields in the data file, and a line break would split the record,
    // so none of them may appear in the notes.
    std::string forbidden = "\r\n";
    forbidden += FIELD_SEPARATOR;
    if (record.notes.find_first_of(forbidden) != std::string::npos) {
        return false;
    }

    return true;
}

// Adds a service record and raises the vehicle's odometer to the record's reading.
// Rejects: unknown vehicle, invalid date, type, cost or notes, and an odometer lower than the
// vehicle's latest known reading. Returns true when the record is stored.
bool addServiceRecord(Database& db, const ServiceRecord& newRecord) {
    int vehicleIndex = findVehicleIndexById(db, newRecord.vehicleId);
    if (vehicleIndex == -1) {
        return false;
    }
    if (!hasValidServiceValues(newRecord)) {
        return false;
    }
    if (newRecord.odometerKm < db.vehicles[vehicleIndex].odometerKm) {
        return false;
    }
    if (db.serviceRecordCount == db.serviceRecordCapacity) {
        growServiceRecords(db);
    }

    db.serviceRecords[db.serviceRecordCount] = newRecord;
    db.serviceRecordCount++;

    updateOdometer(db, newRecord.vehicleId, newRecord.odometerKm);
    return true;
}

// ---------------------------------------------------------------
// Part 2: looking up the latest service
// ---------------------------------------------------------------

// Returns true if record 'candidate' is later than record 'current':
// a higher odometer reading wins; on the same reading, the later date wins.
static bool isLaterService(const ServiceRecord& candidate, const ServiceRecord& current) {
    if (candidate.odometerKm != current.odometerKm) {
        return candidate.odometerKm > current.odometerKm;
    }
    return compareDates(candidate.date, current.date) > 0;
}

// Returns the index of the latest record of this type for the vehicle, or -1 if there is none.
// "Latest" means the highest odometer reading; on a tie, the later date.
static int findLatestServiceIndex(const Database& db, int vehicleId, ServiceType type) {
    int bestIndex = -1;

    for (int i = 0; i < db.serviceRecordCount; i++) {
        const ServiceRecord& record = db.serviceRecords[i];
        if (record.vehicleId != vehicleId || record.type != type) {
            continue;       // not the right vehicle or service type
        }

        if (bestIndex == -1 || isLaterService(record, db.serviceRecords[bestIndex])) {
            bestIndex = i;
        }
    }

    return bestIndex;
}

// Odometer of the latest record of this type for the vehicle, or -1 if none.
int lastServiceOdometer(const Database& db, int vehicleId, ServiceType type) {
    int index = findLatestServiceIndex(db, vehicleId, type);

    if (index == -1) {
        return -1;
    }

    return db.serviceRecords[index].odometerKm;
}

// Date of the latest record of this type for the vehicle. Returns false if there is none.
bool lastServiceDate(const Database& db, int vehicleId, ServiceType type, Date& result) {
    int index = findLatestServiceIndex(db, vehicleId, type);

    if (index == -1) {
        return false;
    }

    result = db.serviceRecords[index].date;
    return true;
}

// ---------------------------------------------------------------
// Part 3: intervals, kilometres until due and alert levels
// ---------------------------------------------------------------

// Returns the service interval in km that this vehicle uses for the given service type.
int intervalFor(const Vehicle& vehicle, ServiceType type) {
    int interval = 0;

    switch (type) {
        case SERVICE_OIL_CHANGE:
            interval = vehicle.oilChangeIntervalKm;
            break;
        case SERVICE_OIL_LEVEL_CHECK:
            interval = vehicle.oilCheckIntervalKm;
            break;
        case SERVICE_FILTER_CHANGE:
            interval = vehicle.filterIntervalKm;
            break;
        default:
            interval = 0;
            break;
    }

    return interval;
}

// Lowers 'lowest' to 'odometerKm' if this reading is the first one seen or is smaller.
// hasRecord tells whether an earlier reading was already seen.
static void keepLowest(int odometerKm, bool& hasRecord, int& lowest) {
    if (!hasRecord || odometerKm < lowest) {
        lowest = odometerKm;
        hasRecord = true;
    }
}

// Returns the lowest odometer reading stored for this vehicle (fuel logs and service records),
// or the vehicle's own odometer if it has no records. It is where counting starts for a
// service that has never been recorded.
static int firstKnownOdometer(const Database& db, const Vehicle& vehicle) {
    int lowest = vehicle.odometerKm;
    bool hasRecord = false;

    for (int i = 0; i < db.fuelLogCount; i++) {
        if (db.fuelLogs[i].vehicleId == vehicle.id) {
            keepLowest(db.fuelLogs[i].odometerKm, hasRecord, lowest);
        }
    }

    for (int i = 0; i < db.serviceRecordCount; i++) {
        if (db.serviceRecords[i].vehicleId == vehicle.id) {
            keepLowest(db.serviceRecords[i].odometerKm, hasRecord, lowest);
        }
    }

    return lowest;
}

// Kilometres left until the next service of this type (negative = overdue).
// Next service = odometer of the last record + interval. If there has never been a record,
// counting starts at the vehicle's first known odometer reading.
int kmUntilDue(const Database& db, const Vehicle& vehicle, ServiceType type) {
    int startKm = lastServiceOdometer(db, vehicle.id, type);

    if (startKm == -1) {
        startKm = firstKnownOdometer(db, vehicle);
    }

    int dueAtKm = startKm + intervalFor(vehicle, type);
    return dueAtKm - vehicle.odometerKm;
}

// Below 0 km left is overdue, 0 to DUE_SOON_KM is due soon, anything more is fine.
AlertLevel getAlertLevel(int kmRemaining) {
    AlertLevel level = ALERT_OK;

    if (kmRemaining < 0) {
        level = ALERT_OVERDUE;
    } else if (kmRemaining <= DUE_SOON_KM) {
        level = ALERT_DUE_SOON;
    }

    return level;
}

// Fills 'alerts' with every due-soon or overdue item of every vehicle. Overdue items are
// stored first, so they are never the ones cut off when 'maxAlerts' is reached.
// Returns how many alerts were written (never more than maxAlerts).
int buildAlerts(const Database& db, Alert alerts[], int maxAlerts) {
    int alertCount = 0;

    // Pass 0 stores the overdue items, pass 1 stores the due-soon items.
    for (int pass = 0; pass < 2; pass++) {
        AlertLevel wantedLevel = (pass == 0) ? ALERT_OVERDUE : ALERT_DUE_SOON;

        for (int v = 0; v < db.vehicleCount; v++) {
            for (int t = 0; t < SERVICE_TYPE_COUNT; t++) {
                if (alertCount >= maxAlerts) {
                    return alertCount;
                }

                ServiceType type = static_cast<ServiceType>(t);
                int kmRemaining = kmUntilDue(db, db.vehicles[v], type);
                if (getAlertLevel(kmRemaining) != wantedLevel) {
                    continue;
                }

                alerts[alertCount].vehicleId = db.vehicles[v].id;
                alerts[alertCount].type = type;
                alerts[alertCount].kmRemaining = kmRemaining;
                alerts[alertCount].level = wantedLevel;
                alertCount++;
            }
        }
    }

    return alertCount;
}

// Returns the name of a service type for display.
const char* serviceTypeName(ServiceType type) {
    switch (type) {
        case SERVICE_OIL_CHANGE:
            return "Oil change";
        case SERVICE_OIL_LEVEL_CHECK:
            return "Oil level check";
        case SERVICE_FILTER_CHANGE:
            return "Filter change";
        default:
            return "Unknown service";
    }
}

// ---------------------------------------------------------------
// Part 4 (stretch): predicting the date of the next service
// ---------------------------------------------------------------

// The earliest and the latest dated odometer reading of one vehicle (used only in this file).
struct ReadingRange {
    bool hasReading;    // false until the first reading is added
    Date firstDate;
    int firstKm;
    Date lastDate;
    int lastKm;
};

// Updates the range with one more reading.
// On the same date, the lower reading counts as earlier and the higher as later.
static void considerReading(ReadingRange& range, const Date& date, int odometerKm) {
    if (!range.hasReading) {
        range.firstDate = date;
        range.firstKm = odometerKm;
        range.lastDate = date;
        range.lastKm = odometerKm;
        range.hasReading = true;
        return;
    }

    int firstCompare = compareDates(date, range.firstDate);
    if (firstCompare < 0 || (firstCompare == 0 && odometerKm < range.firstKm)) {
        range.firstDate = date;
        range.firstKm = odometerKm;
    }

    int lastCompare = compareDates(date, range.lastDate);
    if (lastCompare > 0 || (lastCompare == 0 && odometerKm > range.lastKm)) {
        range.lastDate = date;
        range.lastKm = odometerKm;
    }
}

// Average kilometres per day of a vehicle, from its earliest to its latest dated reading.
// Returns false if there are not at least two readings on different days with a higher km.
static bool calcKmPerDay(const Database& db, int vehicleId, double& kmPerDay) {
    ReadingRange range = {false, {1, 1, 1900}, 0, {1, 1, 1900}, 0};

    for (int i = 0; i < db.fuelLogCount; i++) {
        if (db.fuelLogs[i].vehicleId == vehicleId) {
            considerReading(range, db.fuelLogs[i].date, db.fuelLogs[i].odometerKm);
        }
    }

    for (int i = 0; i < db.serviceRecordCount; i++) {
        if (db.serviceRecords[i].vehicleId == vehicleId) {
            considerReading(range, db.serviceRecords[i].date, db.serviceRecords[i].odometerKm);
        }
    }

    if (!range.hasReading) {
        return false;
    }

    int days = daysBetween(range.firstDate, range.lastDate);
    int distanceKm = range.lastKm - range.firstKm;
    if (days <= 0 || distanceKm <= 0) {
        return false;
    }

    kmPerDay = static_cast<double>(distanceKm) / days;
    return true;
}

// Predicts the calendar date of the next service of this type from the vehicle's average
// kilometres per day. If the service is already due or overdue, the result is today.
// Returns false if the vehicle is unknown or there is not enough data to estimate.
bool predictDueDate(const Database& db, int vehicleId, ServiceType type, Date& result) {
    int vehicleIndex = findVehicleIndexById(db, vehicleId);
    if (vehicleIndex == -1 || !isValidServiceType(type)) {
        return false;
    }

    double kmPerDay = 0.0;
    if (!calcKmPerDay(db, vehicleId, kmPerDay)) {
        return false;
    }

    Date today = getTodayDate();
    int kmRemaining = kmUntilDue(db, db.vehicles[vehicleIndex], type);

    if (kmRemaining <= 0) {
        result = today;
        return true;
    }

    double daysNeeded = std::ceil(kmRemaining / kmPerDay);
    if (daysNeeded > MAX_PREDICT_DAYS) {
        return false;
    }

    Date predicted = addDays(today, static_cast<int>(daysNeeded));
    if (!isValidDate(predicted)) {
        return false;
    }

    result = predicted;
    return true;
}
