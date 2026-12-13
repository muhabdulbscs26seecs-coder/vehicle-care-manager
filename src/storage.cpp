// storage.cpp - M6. Owner: Ch M. Arham Imran.
#include <fstream>
#include "storage.h"
#include "vehicles.h"
#include "datetime_utils.h"

bool saveDatabase(const Database& db, const std::string& folder) {
    // TODO: ofstream for each of the four files, one record per line
    return false;
}

bool loadDatabase(Database& db, const std::string& folder, int& skippedLines) {
    // TODO: ifstream, getline, splitFields, convert, call the add functions or fill directly
    skippedLines = 0;
    return true;
}

int splitFields(const std::string& line, std::string fields[], int maxFields) {
    // TODO: split on FIELD_SEPARATOR, return the number of fields found
    return 0;
}

bool exportSummaryReport(const Database& db, int vehicleId, const std::string& filePath) {
    // TODO: write mileage, cost summary and alerts to a text file
    return false;
}
