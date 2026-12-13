// types.h - SHARED CONTRACT for all modules.
// Changing anything in this file affects all three members.
// Rule: edit only after the whole group agrees, through a Pull Request.

#ifndef TYPES_H
#define TYPES_H

#include <string>

// ---------------------------------------------------------------
// Constants (UPPER_SNAKE_CASE)
// ---------------------------------------------------------------
const int MAX_REG_LEN        = 16;   // registration number, including '\0'
const int INITIAL_CAPACITY   = 10;   // starting size of each dynamic array
const int MAX_ALERTS         = 30;   // alerts shown at start-up
const int MAX_PERIODS        = 8;    // columns in the cost matrix
const int DUE_SOON_KM        = 200;  // "due soon" warning window (tunable)
const char FIELD_SEPARATOR   = '|';  // used in the data files
const char DATA_FOLDER[]     = "data/";

// ---------------------------------------------------------------
// Enumerations (values start at 0 and are saved to files as ints)
// ---------------------------------------------------------------
enum VehicleType     { VEHICLE_BIKE, VEHICLE_CAR };
enum FuelType        { FUEL_PETROL, FUEL_DIESEL, FUEL_CNG, FUEL_HYBRID };

// Maintenance that the alert engine (M4) tracks by kilometres
enum ServiceType     { SERVICE_OIL_CHANGE, SERVICE_OIL_LEVEL_CHECK,
                       SERVICE_FILTER_CHANGE, SERVICE_TYPE_COUNT };

// Expense categories used by the cost analytics (M5)
enum ExpenseCategory { EXPENSE_FUEL, EXPENSE_OIL, EXPENSE_FILTER,
                       EXPENSE_REPAIR, EXPENSE_OTHER, EXPENSE_CATEGORY_COUNT };

enum AlertLevel      { ALERT_OK, ALERT_DUE_SOON, ALERT_OVERDUE };
enum PeriodType      { PERIOD_WEEK, PERIOD_MONTH };

// ---------------------------------------------------------------
// Records (PascalCase structs, camelCase members)
// ---------------------------------------------------------------
struct Date {
    int day;
    int month;
    int year;
};

struct Vehicle {
    int         id;                    // unique, never reused
    std::string name;                  // e.g. "Motorcycle A"
    char        registration[MAX_REG_LEN];
    VehicleType type;
    FuelType    fuelType;
    int         odometerKm;            // latest known reading
    int         oilChangeIntervalKm;   // set per vehicle from its manual
    int         oilCheckIntervalKm;
    int         filterIntervalKm;
};

struct FuelLog {
    int    vehicleId;
    Date   date;
    int    odometerKm;
    double litres;
    double pricePerLitre;              // total cost = litres * pricePerLitre
    bool   isFullTank;                 // needed for the full-to-full mileage method
};

struct ServiceRecord {
    int         vehicleId;
    Date        date;
    int         odometerKm;
    ServiceType type;
    double      cost;                  // Rs, may be 0 for a simple level check
    std::string notes;                 // must not contain '|'
};

struct Expense {                        // other costs: repairs, parking, etc.
    int             vehicleId;
    Date            date;
    ExpenseCategory category;
    double          amount;            // Rs
    std::string     description;       // must not contain '|'
};

struct Alert {                          // produced by M4, displayed by M1
    int         vehicleId;
    ServiceType type;
    int         kmRemaining;           // negative means overdue
    AlertLevel  level;
};

// ---------------------------------------------------------------
// Database: ONE object holds all data. Pass it to functions by reference.
// No global variables. Arrays are dynamic (new / delete[]) - see M2.
// ---------------------------------------------------------------
struct Database {
    Vehicle*       vehicles;
    int            vehicleCount;
    int            vehicleCapacity;

    FuelLog*       fuelLogs;
    int            fuelLogCount;
    int            fuelLogCapacity;

    ServiceRecord* serviceRecords;
    int            serviceRecordCount;
    int            serviceRecordCapacity;

    Expense*       expenses;
    int            expenseCount;
    int            expenseCapacity;

    int            nextVehicleId;      // next id to hand out
};

#endif
