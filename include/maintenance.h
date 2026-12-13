// maintenance.h - M4: Maintenance records and alerts. Owner: Muhammad Abdullah.
// This is the core safety feature of the project. No cin / cout here.

#ifndef MAINTENANCE_H
#define MAINTENANCE_H

#include "types.h"

// Adds a service record (oil change, oil level check, filter change).
// Rejects: unknown vehicle, invalid date, odometer lower than previous records.
bool addServiceRecord(Database& db, const ServiceRecord& newRecord);

// Odometer of the latest record of this type for the vehicle, or -1 if none.
int  lastServiceOdometer(const Database& db, int vehicleId, ServiceType type);
bool lastServiceDate(const Database& db, int vehicleId, ServiceType type, Date& result);

int  intervalFor(const Vehicle& vehicle, ServiceType type);   // interval in km from the vehicle

// Kilometres left until the next service of this type (negative = overdue).
// If there has never been a record, treat the vehicle's first odometer reading as the start.
int  kmUntilDue(const Database& db, const Vehicle& vehicle, ServiceType type);

AlertLevel getAlertLevel(int kmRemaining);    // uses DUE_SOON_KM from types.h

// Fills 'alerts' with every due-soon or overdue item across all vehicles.
// Returns how many alerts were written (never more than maxAlerts).
int  buildAlerts(const Database& db, Alert alerts[], int maxAlerts);

const char* serviceTypeName(ServiceType type);    // "Oil change", ...

// STRETCH: predicted calendar date of the next service from the average km per day.
bool predictDueDate(const Database& db, int vehicleId, ServiceType type, Date& result);

#endif
