// ui.cpp - M1. Owner: Muhammad Abdullah. The only file that uses cin / cout.
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <cctype>
#include <cmath>
#include "ui.h"
#include "maintenance.h"
#include "datetime_utils.h"

// Reads one complete line. Throwing on end-of-input prevents an endless re-prompt loop.
static std::string readInputLine(const std::string& prompt) {
    std::string line;
    std::cout << prompt;

    if (!std::getline(std::cin, line)) {
        throw std::runtime_error("Input stream closed.");
    }

    return line;
}

// Removes whitespace from both ends of a string.
static std::string trimWhitespace(const std::string& text) {
    std::size_t first = text.find_first_not_of(" \t\n\r\f\v");

    if (first == std::string::npos) {
        return "";
    }

    std::size_t last = text.find_last_not_of(" \t\n\r\f\v");
    return text.substr(first, last - first + 1);
}

// Reads an integer and repeats until it is within the inclusive range.
int readIntInRange(const std::string& prompt, int minValue, int maxValue) {
    if (minValue > maxValue) {
        throw std::invalid_argument("Minimum value cannot exceed maximum value.");
    }

    while (true) {
        std::string line = trimWhitespace(readInputLine(prompt));
        std::istringstream input(line);
        long long value = 0;
        char extraCharacter = '\0';

        if ((input >> value) && !(input >> extraCharacter)
            && value >= minValue && value <= maxValue) {
            return static_cast<int>(value);
        }

        std::cout << "Invalid input. Enter a whole number from "
                  << minValue << " to " << maxValue << ".\n";
    }
}

// Reads a finite positive number and repeats for invalid input.
double readPositiveDouble(const std::string& prompt) {
    while (true) {
        std::string line = trimWhitespace(readInputLine(prompt));
        std::istringstream input(line);
        double value = 0.0;
        char extraCharacter = '\0';

        if ((input >> value) && !(input >> extraCharacter)
            && std::isfinite(value) && value > 0.0) {
            return value;
        }

        std::cout << "Invalid input. Enter a number greater than zero.\n";
    }
}

// Reads non-empty text and rejects the file-field separator.
std::string readNonEmptyLine(const std::string& prompt) {
    while (true) {
        std::string value = trimWhitespace(readInputLine(prompt));

        if (value.empty()) {
            std::cout << "Input cannot be empty. Please try again.\n";
            continue;
        }

        if (value.find('|') != std::string::npos) {
            std::cout << "The character '|' is not allowed. Please try again.\n";
            continue;
        }

        return value;
    }
}

// Reads a real calendar date in the required DD-MM-YYYY format.
Date readDate(const std::string& prompt) {
    while (true) {
        std::string text = trimWhitespace(readInputLine(prompt));
        Date date;

        if (parseDate(text, date)) {
            return date;
        }

        std::cout << "Invalid date. Use DD-MM-YYYY (years 1900 to 2100).\n";
    }
}

// Reads yes/no input, accepting either letter case.
bool readYesNo(const std::string& prompt) {
    while (true) {
        std::string answer = trimWhitespace(readInputLine(prompt));

        if (answer.size() == 1) {
            char choice = static_cast<char>(
                std::tolower(static_cast<unsigned char>(answer[0])));

            if (choice == 'y') {
                return true;
            }

            if (choice == 'n') {
                return false;
            }
        }

        std::cout << "Please enter Y or N.\n";
    }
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
