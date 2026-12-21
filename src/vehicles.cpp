// vehicles.cpp - M2: Vehicle manager and database memory. Owner: Aliyan Ahmed.
// No cin / cout in this file: functions take values, return values, and ui.cpp prints.

#include <cctype>
#include <cstring>
#include "vehicles.h"

// ---------------------------------------------------------------
// Part 1: database memory (new / delete[])
// ---------------------------------------------------------------

// Allocates each dynamic array with INITIAL_CAPACITY slots and sets all counts to 0.
// "new Type[n]()" creates n empty records on the heap; the () sets every number to 0.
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

// ---------------------------------------------------------------
// Part 2: growing the arrays (shared with M3, M4 and M5 owners)
// ---------------------------------------------------------------

// Returns the new capacity: double the old one, or INITIAL_CAPACITY if the array was empty.
static int nextCapacity(int currentCapacity) {
    return (currentCapacity > 0) ? currentCapacity * 2 : INITIAL_CAPACITY;
}

// Doubles the vehicle array, copies every stored vehicle, then frees the old block.
void growVehicles(Database& db) {
    int newCapacity = nextCapacity(db.vehicleCapacity);
    Vehicle* bigger = new Vehicle[newCapacity]();
    for (int i = 0; i < db.vehicleCount; i++) {
        bigger[i] = db.vehicles[i];
    }
    delete[] db.vehicles;
    db.vehicles = bigger;
    db.vehicleCapacity = newCapacity;
}

// Doubles the fuel log array, copies every stored log, then frees the old block.
void growFuelLogs(Database& db) {
    int newCapacity = nextCapacity(db.fuelLogCapacity);
    FuelLog* bigger = new FuelLog[newCapacity]();
    for (int i = 0; i < db.fuelLogCount; i++) {
        bigger[i] = db.fuelLogs[i];
    }
    delete[] db.fuelLogs;
    db.fuelLogs = bigger;
    db.fuelLogCapacity = newCapacity;
}

// Doubles the service record array, copies every stored record, then frees the old block.
void growServiceRecords(Database& db) {
    int newCapacity = nextCapacity(db.serviceRecordCapacity);
    ServiceRecord* bigger = new ServiceRecord[newCapacity]();
    for (int i = 0; i < db.serviceRecordCount; i++) {
        bigger[i] = db.serviceRecords[i];
    }
    delete[] db.serviceRecords;
    db.serviceRecords = bigger;
    db.serviceRecordCapacity = newCapacity;
}

// Doubles the expense array, copies every stored expense, then frees the old block.
void growExpenses(Database& db) {
    int newCapacity = nextCapacity(db.expenseCapacity);
    Expense* bigger = new Expense[newCapacity]();
    for (int i = 0; i < db.expenseCount; i++) {
        bigger[i] = db.expenses[i];
    }
    delete[] db.expenses;
    db.expenses = bigger;
    db.expenseCapacity = newCapacity;
}

// ---------------------------------------------------------------
// Part 3: searching, sorting and checking vehicle data
// ---------------------------------------------------------------

// Returns true if the registration is 1 to MAX_REG_LEN-1 characters long, all letters, digits or '-'.
bool isValidRegistration(const char* registration) {
    if (registration == nullptr) {
        return false;
    }
    int length = 0;
    while (length < MAX_REG_LEN && registration[length] != '\0') {
        length++;
    }
    if (length == 0 || length >= MAX_REG_LEN) {
        return false;
    }
    for (int i = 0; i < length; i++) {
        char letter = registration[i];
        bool isAllowed = (std::isalnum(static_cast<unsigned char>(letter)) != 0) || letter == '-';
        if (!isAllowed) {
            return false;
        }
    }
    return true;
}

// Compares two registration strings ignoring letter case. Both must be null-terminated within MAX_REG_LEN.
static bool sameRegistrationIgnoreCase(const char* first, const char* second) {
    for (int i = 0; i < MAX_REG_LEN; i++) {
        int firstLetter = std::tolower(static_cast<unsigned char>(first[i]));
        int secondLetter = std::tolower(static_cast<unsigned char>(second[i]));
        if (firstLetter != secondLetter) {
            return false;
        }
        if (first[i] == '\0') {
            return true;
        }
    }
    return true;
}

// Linear search, because sortVehiclesByName reorders the array, so the ids are no longer in order.
int findVehicleIndexById(const Database& db, int vehicleId) {
    for (int i = 0; i < db.vehicleCount; i++) {
        if (db.vehicles[i].id == vehicleId) {
            return i;
        }
    }
    return -1;
}

// Returns the index of the vehicle with this registration (case-insensitive), or -1.
int findVehicleIndexByRegistration(const Database& db, const char* registration) {
    if (!isValidRegistration(registration)) {
        return -1;
    }
    for (int i = 0; i < db.vehicleCount; i++) {
        if (sameRegistrationIgnoreCase(db.vehicles[i].registration, registration)) {
            return i;
        }
    }
    return -1;
}

// Selection sort of the vehicles by name, A to Z.
void sortVehiclesByName(Database& db) {
    for (int i = 0; i < db.vehicleCount - 1; i++) {
        int smallest = i;
        for (int j = i + 1; j < db.vehicleCount; j++) {
            if (db.vehicles[j].name < db.vehicles[smallest].name) {
                smallest = j;
            }
        }
        if (smallest != i) {
            Vehicle temp = db.vehicles[i];
            db.vehicles[i] = db.vehicles[smallest];
            db.vehicles[smallest] = temp;
        }
    }
}

// Raises the stored odometer if the new reading is higher. It never lowers it.
void updateOdometer(Database& db, int vehicleId, int odometerKm) {
    int index = findVehicleIndexById(db, vehicleId);
    if (index == -1) {
        return;
    }
    if (odometerKm > db.vehicles[index].odometerKm) {
        db.vehicles[index].odometerKm = odometerKm;
    }
}

// ---------------------------------------------------------------
// Part 4: adding, editing and removing vehicles
// ---------------------------------------------------------------

// Copies a registration into a fixed char array and always ends it with '\0'.
static void copyRegistration(char* destination, const char* source) {
    std::strncpy(destination, source, MAX_REG_LEN - 1);
    destination[MAX_REG_LEN - 1] = '\0';
}

// Returns true if the name is not empty/only spaces and does not contain the '|' separator.
static bool hasValidName(const Vehicle& vehicle) {
    if (vehicle.name.find_first_not_of(' ') == std::string::npos) {
        return false;
    }
    if (vehicle.name.find(FIELD_SEPARATOR) != std::string::npos) {
        return false;
    }
    return true;
}

// Returns true if the registration has a valid format and no OTHER vehicle uses it.
// ownId is the vehicle being edited (-1 when adding), so a vehicle may keep its own registration.
static bool hasValidRegistration(const Database& db, const Vehicle& vehicle, int ownId) {
    if (!isValidRegistration(vehicle.registration)) {
        return false;
    }
    int sameRegistrationIndex = findVehicleIndexByRegistration(db, vehicle.registration);
    if (sameRegistrationIndex != -1 && db.vehicles[sameRegistrationIndex].id != ownId) {
        return false;
    }
    return true;
}

// Returns true if the vehicle type and the fuel type are values of their enums.
static bool hasValidTypes(const Vehicle& vehicle) {
    int typeValue = static_cast<int>(vehicle.type);
    if (typeValue < VEHICLE_BIKE || typeValue > VEHICLE_CAR) {
        return false;
    }
    int fuelValue = static_cast<int>(vehicle.fuelType);
    if (fuelValue < FUEL_PETROL || fuelValue > FUEL_HYBRID) {
        return false;
    }
    return true;
}

// Returns true if the odometer is not negative and every service interval is above 0.
static bool hasValidNumbers(const Vehicle& vehicle) {
    if (vehicle.odometerKm < 0) {
        return false;
    }
    if (vehicle.oilChangeIntervalKm <= 0 || vehicle.oilCheckIntervalKm <= 0
        || vehicle.filterIntervalKm <= 0) {
        return false;
    }
    return true;
}

// Checks every field except the id. ownId is the vehicle being edited (-1 when adding).
static bool isValidVehicleFields(const Database& db, const Vehicle& vehicle, int ownId) {
    return hasValidName(vehicle)
        && hasValidRegistration(db, vehicle, ownId)
        && hasValidTypes(vehicle)
        && hasValidNumbers(vehicle);
}

// Copies the details that add and edit handle in the same way. It does NOT copy the id
// or the odometer, because those two follow different rules in addVehicle and editVehicle.
static void copyVehicleDetails(Vehicle& target, const Vehicle& source) {
    target.name = source.name;
    copyRegistration(target.registration, source.registration);
    target.type = source.type;
    target.fuelType = source.fuelType;
    target.oilChangeIntervalKm = source.oilChangeIntervalKm;
    target.oilCheckIntervalKm = source.oilCheckIntervalKm;
    target.filterIntervalKm = source.filterIntervalKm;
}

// Validates and appends a new vehicle. The id is assigned here and never reused.
// Returns the new id, or -1 if the data is invalid.
int addVehicle(Database& db, const Vehicle& newVehicle) {
    if (!isValidVehicleFields(db, newVehicle, -1)) {
        return -1;
    }
    if (db.vehicleCount == db.vehicleCapacity) {
        growVehicles(db);
    }

    Vehicle& slot = db.vehicles[db.vehicleCount];
    slot.id = db.nextVehicleId;
    copyVehicleDetails(slot, newVehicle);
    slot.odometerKm = newVehicle.odometerKm;

    int assignedId = db.nextVehicleId;
    db.vehicleCount++;
    db.nextVehicleId++;
    return assignedId;
}

// Replaces the details of an existing vehicle. The id stays the same.
// The odometer only goes up, the same rule as updateOdometer.
bool editVehicle(Database& db, int vehicleId, const Vehicle& updated) {
    int index = findVehicleIndexById(db, vehicleId);
    if (index == -1) {
        return false;
    }
    if (!isValidVehicleFields(db, updated, vehicleId)) {
        return false;
    }

    Vehicle& target = db.vehicles[index];
    copyVehicleDetails(target, updated);
    if (updated.odometerKm > target.odometerKm) {
        target.odometerKm = updated.odometerKm;
    }
    return true;
}

// Removes a vehicle and every fuel log, service record and expense that belongs to it,
// so no record is left pointing at a missing vehicle. Returns false if the id is unknown.
bool removeVehicle(Database& db, int vehicleId) {
    int index = findVehicleIndexById(db, vehicleId);
    if (index == -1) {
        return false;
    }

    // Close the gap: move every later vehicle one place to the left.
    for (int i = index; i < db.vehicleCount - 1; i++) {
        db.vehicles[i] = db.vehicles[i + 1];
    }
    db.vehicleCount--;

    // For each record array below: copy the records of OTHER vehicles to the front and
    // count them in 'kept'. That count becomes the new size, so this vehicle's records vanish.
    int kept = 0;
    for (int i = 0; i < db.fuelLogCount; i++) {
        if (db.fuelLogs[i].vehicleId != vehicleId) {
            db.fuelLogs[kept] = db.fuelLogs[i];
            kept++;
        }
    }
    db.fuelLogCount = kept;

    kept = 0;
    for (int i = 0; i < db.serviceRecordCount; i++) {
        if (db.serviceRecords[i].vehicleId != vehicleId) {
            db.serviceRecords[kept] = db.serviceRecords[i];
            kept++;
        }
    }
    db.serviceRecordCount = kept;

    kept = 0;
    for (int i = 0; i < db.expenseCount; i++) {
        if (db.expenses[i].vehicleId != vehicleId) {
            db.expenses[kept] = db.expenses[i];
            kept++;
        }
    }
    db.expenseCount = kept;

    return true;
}