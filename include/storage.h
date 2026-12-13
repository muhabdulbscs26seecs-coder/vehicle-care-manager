// storage.h - M6: File storage and reports. Owner: Ch M. Arham Imran.
// File formats are described in docs/ARCHITECTURE.md (one record per line, fields
// separated by '|', dates as DD-MM-YYYY, enums saved as ints).

#ifndef STORAGE_H
#define STORAGE_H

#include <string>
#include "types.h"

// Writes vehicles.txt, fuel_logs.txt, service_records.txt and expenses.txt into 'folder'.
bool saveDatabase(const Database& db, const std::string& folder);

// Reads the four files. A missing file is NOT an error (first run): returns true with empty data.
// A damaged line is skipped, and the number of skipped lines is written to skippedLines.
bool loadDatabase(Database& db, const std::string& folder, int& skippedLines);

// Splits a line like "1|Motorcycle A|ABC-123|0" into pieces (string processing).
int  splitFields(const std::string& line, std::string fields[], int maxFields);

// Writes a printable summary (mileage, costs, alerts) for one vehicle to a text file.
bool exportSummaryReport(const Database& db, int vehicleId, const std::string& filePath);

#endif
