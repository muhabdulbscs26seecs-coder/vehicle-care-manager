// datetime_utils.cpp - Owner: Muhammad Abdullah.
#include "datetime_utils.h"

// Valid year range for every date in the program (see ARCHITECTURE.md, section 7).
const int MIN_VALID_YEAR = 1900;
const int MAX_VALID_YEAR = 2100;

// Returns true if the year is a leap year in the Gregorian calendar.
bool isLeapYear(int year) {
    bool isLeap = false;

    if (year % 400 == 0) {
        isLeap = true;      // 1600, 2000, 2400: divisible by 400
    } else if (year % 100 == 0) {
        isLeap = false;     // 1900, 2100: century years are not leap years
    } else if (year % 4 == 0) {
        isLeap = true;      // 2024, 2028: ordinary leap years
    }

    return isLeap;
}

// Returns the number of days in the given month (1-12), or 0 if the month is invalid.
int daysInMonth(int month, int year) {
    int days = 0;

    switch (month) {
        case 1:
        case 3:
        case 5:
        case 7:
        case 8:
        case 10:
        case 12:
            days = 31;
            break;
        case 4:
        case 6:
        case 9:
        case 11:
            days = 30;
            break;
        case 2:
            days = isLeapYear(year) ? 29 : 28;
            break;
        default:
            days = 0;       // month is not 1-12
            break;
    }

    return days;
}

// Returns true if the date is a real calendar date inside the allowed year range.
bool isValidDate(const Date& date) {
    if (date.year < MIN_VALID_YEAR || date.year > MAX_VALID_YEAR) {
        return false;
    }

    if (date.month < 1 || date.month > 12) {
        return false;
    }

    // The month is valid here, so daysInMonth gives a real number (28 to 31).
    if (date.day < 1 || date.day > daysInMonth(date.month, date.year)) {
        return false;
    }

    return true;
}

int compareDates(const Date& a, const Date& b) {
    // TODO: compare year, then month, then day
    return 0;
}

int dayNumber(const Date& date) {
    // TODO: count days since a fixed start (loop over years and months)
    return 0;
}

int daysBetween(const Date& from, const Date& to) {
    // TODO: dayNumber(to) - dayNumber(from)
    return 0;
}

Date addDays(const Date& date, int days) {
    // TODO: move forward or backward day by day (or via dayNumber)
    return date;
}

int weekdayOf(const Date& date) {
    // TODO: use dayNumber and modulo 7 against a known Monday
    return 0;
}

Date getTodayDate() {
    // TODO: <ctime> time(), localtime()
    Date today = {1, 1, 2026};
    return today;
}

std::string dateToString(const Date& date) {
    // TODO: "DD-MM-YYYY" with leading zeros
    return "";
}

bool parseDate(const std::string& text, Date& result) {
    // TODO: split on '-', convert to ints, then isValidDate
    return false;
}
