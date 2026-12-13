// ui.cpp - M1. Owner: Muhammad Abdullah. The only file that uses cin / cout.
#include <iostream>
#include "ui.h"
#include "maintenance.h"

int readIntInRange(const std::string& prompt, int minValue, int maxValue) {
    // TODO: loop until the user enters an integer in range; clear cin on bad input
    return minValue;
}

double readPositiveDouble(const std::string& prompt) {
    // TODO: same idea, value must be > 0
    return 1.0;
}

std::string readNonEmptyLine(const std::string& prompt) {
    // TODO: getline; reject empty text and the '|' character
    return "";
}

Date readDate(const std::string& prompt) {
    // TODO: read text, use parseDate from datetime_utils.h, re-ask if invalid
    Date date = {1, 1, 2026};
    return date;
}

bool readYesNo(const std::string& prompt) {
    // TODO: accept y / n in either case
    return false;
}

void showAlerts(const Database& db, const Alert alerts[], int alertCount) {
    // TODO: print each alert with vehicle name, service name and km remaining
    //       (use serviceTypeName from maintenance.h); print "No alerts" if none
}

void showMainMenu() {
    // TODO: numbered options: vehicles, refuel, maintenance, analytics, exit
}

void runMainLoop(Database& db) {
    // TODO: do-while loop, readIntInRange, switch calling the screens below
    std::cout << "TODO: main menu\n";
}

void vehicleMenu(Database& db) {
    // TODO (Aliyan): add / edit / remove / list vehicles using vehicles.h
}

void refuelScreen(Database& db) {
    // TODO (Aliyan): choose vehicle, read refuel details, call addFuelLog, show mileage
}

void maintenanceScreen(Database& db) {
    // TODO (Muhammad): record oil check / oil change / filter change, show kmUntilDue
}

void analyticsScreen(const Database& db) {
    // TODO (Arham): weekly / monthly cost table, comparison with previous period
}
