// datetime_utils.h - SHARED date helpers. Owner: Muhammad Abdullah (write FIRST).
// Everyone needs these, so finish and test them before the other modules.
// Pure functions: no cin / cout inside.

#ifndef DATETIME_UTILS_H
#define DATETIME_UTILS_H

#include <string>
#include "types.h"

bool isLeapYear(int year);
int  daysInMonth(int month, int year);
bool isValidDate(const Date& date);

int  compareDates(const Date& a, const Date& b);   // -1 if a<b, 0 if equal, 1 if a>b
int  dayNumber(const Date& date);                  // days counted from a fixed start date
int  daysBetween(const Date& from, const Date& to);// can be negative
Date addDays(const Date& date, int days);
int  weekdayOf(const Date& date);                  // 0 = Monday ... 6 = Sunday

Date getTodayDate();                               // uses <ctime>

std::string dateToString(const Date& date);        // "DD-MM-YYYY"
bool        parseDate(const std::string& text, Date& result);  // false if invalid

#endif
