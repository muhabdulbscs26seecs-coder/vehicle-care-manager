// ui.h - M1: Main menu and input validation. Owner: Muhammad Abdullah.
// This is the ONLY module that talks to the user (cin / cout).
// Later, the raylib GUI replaces this layer; M2-M6 must not print anything,
// so the same logic can serve both the console and the GUI.

#ifndef UI_H
#define UI_H

#include <string>
#include "types.h"

// ----- validated input helpers (re-ask until valid) -----
int         readIntInRange(const std::string& prompt, int minValue, int maxValue);
double      readPositiveDouble(const std::string& prompt);
std::string readNonEmptyLine(const std::string& prompt);   // rejects '|' and empty text
Date        readDate(const std::string& prompt);           // DD-MM-YYYY, must be a real date
bool        readYesNo(const std::string& prompt);

// ----- screens -----
void showAlerts(const Database& db, const Alert alerts[], int alertCount);
void showMainMenu();
void runMainLoop(Database& db);        // do-while loop + switch; calls M2-M5 screens

// ----- screens for the other modules; each member writes the one for their module -----
void vehicleMenu(Database& db);         // M2 owner fills in
void refuelScreen(Database& db);        // M3 owner fills in
void maintenanceScreen(Database& db);   // M4 owner fills in
void analyticsScreen(const Database& db);   // M5 owner fills in

#endif
