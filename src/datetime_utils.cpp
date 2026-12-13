// datetime_utils.cpp - Owner: Muhammad Abdullah. Write and test this FIRST.
#include "datetime_utils.h"

bool isLeapYear(int year) {
    // TODO: divisible by 4, except century years, unless divisible by 400
    return false;
}

int daysInMonth(int month, int year) {
    // TODO: switch on month; February depends on isLeapYear
    return 0;
}

bool isValidDate(const Date& date) {
    // TODO: year range, month 1-12, day 1..daysInMonth
    return false;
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
