// datetime_utils.cpp - Owner: Muhammad Abdullah. 
#include "datetime_utils.h"
#include <ctime>

// Valid year range for every date in the program (see ARCHITECTURE.md, section 7).
const int MIN_VALID_YEAR = 1900;
const int MAX_VALID_YEAR = 2100;

// dayNumber counts days from 01-01-1900, which was a Monday (weekdayOf relies on this).
const int DAY_NUMBER_START_YEAR = 1900;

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

// Returns -1 if a is earlier than b, 0 if they are the same day, 1 if a is later than b.
int compareDates(const Date& a, const Date& b) {
    int result = 0;

    if (a.year < b.year) {
        result = -1;
    } else if (a.year > b.year) {
        result = 1;
    } else if (a.month < b.month) {
        result = -1;
    } else if (a.month > b.month) {
        result = 1;
    } else if (a.day < b.day) {
        result = -1;
    } else if (a.day > b.day) {
        result = 1;
    }

    return result;
}

// Returns the number of days from 01-01-1900 to the date (01-01-1900 itself is day 0).
// Meant for valid dates in the year range 1900 to 2100.
int dayNumber(const Date& date) {
    int total = 0;

    // Add every complete year before this year.
    for (int year = DAY_NUMBER_START_YEAR; year < date.year; year++) {
        total += isLeapYear(year) ? 366 : 365;
    }

    // Add every complete month before this month, in this year.
    for (int month = 1; month < date.month; month++) {
        total += daysInMonth(month, date.year);
    }

    // Add the days passed in this month (day 1 adds nothing).
    total += date.day - 1;

    return total;
}

// Returns how many days it is from one date to another (negative if "to" is earlier).
int daysBetween(const Date& from, const Date& to) {
    return dayNumber(to) - dayNumber(from);
}

// Moves a date forward by exactly one day (31-12-2026 becomes 01-01-2027).
static void stepOneDayForward(Date& date) {
    date.day++;
    if (date.day > daysInMonth(date.month, date.year)) {
        date.day = 1;           // past the end of the month: start the next month
        date.month++;
        if (date.month > 12) {
            date.month = 1;     // past December: start the next year
            date.year++;
        }
    }
}

// Moves a date back by exactly one day (01-01-2027 becomes 31-12-2026).
static void stepOneDayBack(Date& date) {
    date.day--;
    if (date.day < 1) {
        date.month--;           // before the 1st: go to the last day of the previous month
        if (date.month < 1) {
            date.month = 12;    // before January: go to December of the previous year
            date.year--;
        }
        date.day = daysInMonth(date.month, date.year);
    }
}

// Returns the date that is "days" days after the given date (before it, if days is negative).
// The given date must be valid.
Date addDays(const Date& date, int days) {
    Date result = date;
    int remaining = days;

    // Move forward one day at a time.
    while (remaining > 0) {
        stepOneDayForward(result);
        remaining--;
    }

    // Move backward one day at a time.
    while (remaining < 0) {
        stepOneDayBack(result);
        remaining++;
    }

    return result;
}

// Returns the day of the week: 0 = Monday ... 6 = Sunday.
int weekdayOf(const Date& date) {
    // Day 0 (01-01-1900) was a Monday, so the remainder after dividing by 7 is the weekday.
    return dayNumber(date) % 7;
}

// Returns today's date from the computer's clock.
Date getTodayDate() {
    Date today = {1, 1, 2026};          // fallback if the clock cannot be read

    std::time_t now = std::time(nullptr);
    std::tm* local = std::localtime(&now);

    if (local != nullptr) {
        today.day = local->tm_mday;
        today.month = local->tm_mon + 1;        // tm_mon counts from 0
        today.year = local->tm_year + 1900;     // tm_year counts from 1900
    }

    return today;
}

// Returns a number as text with at least two digits: 5 becomes "05", 12 stays "12".
static std::string twoDigits(int number) {
    std::string text = "";

    if (number < 10) {
        text += "0";
    }
    text += std::to_string(number);

    return text;
}

// Returns the date as text in the form "DD-MM-YYYY", for example "05-03-2026".
std::string dateToString(const Date& date) {
    std::string text = twoDigits(date.day);
    text += "-";
    text += twoDigits(date.month);
    text += "-";
    text += std::to_string(date.year);

    return text;
}

// Converts text in the exact form "DD-MM-YYYY" into a Date.
// Returns false (and leaves result unchanged) if the format or the date is invalid.
bool parseDate(const std::string& text, Date& result) {
    // The text must be exactly 10 characters with '-' at positions 2 and 5.
    if (text.size() != 10) {
        return false;
    }
    if (text[2] != '-' || text[5] != '-') {
        return false;
    }

    // Every other position must be a digit.
    for (int i = 0; i < 10; i++) {
        if (i == 2 || i == 5) {
            continue;
        }
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
    }

    // A digit character minus '0' gives its number, e.g. '7' - '0' is 7.
    Date parsed;
    parsed.day = (text[0] - '0') * 10 + (text[1] - '0');
    parsed.month = (text[3] - '0') * 10 + (text[4] - '0');
    parsed.year = (text[6] - '0') * 1000 + (text[7] - '0') * 100
                + (text[8] - '0') * 10 + (text[9] - '0');

    if (!isValidDate(parsed)) {
        return false;
    }

    result = parsed;
    return true;
}