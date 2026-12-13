// analytics.h - M5: Cost analytics. Owner: Ch M. Arham Imran.
// No cin / cout here: fill arrays and return numbers; ui.cpp prints them.

#ifndef ANALYTICS_H
#define ANALYTICS_H

#include "types.h"

// Start date of a period. periodsBack = 0 is the current week/month, 1 is the previous one.
// Weeks start on Monday.
Date periodStart(const Date& today, PeriodType type, int periodsBack);
Date periodEnd(const Date& today, PeriodType type, int periodsBack);

// Total spent by one vehicle on one category between two dates (inclusive).
// Fuel comes from fuel logs, oil and filter from service records, the rest from expenses.
double totalForCategory(const Database& db, int vehicleId, ExpenseCategory category,
                        const Date& from, const Date& to);

// 2-D array: rows = periods (0 = current), columns = ExpenseCategory.
// Fills the first 'periodCount' rows and returns nothing.
void buildCostMatrix(const Database& db, int vehicleId, PeriodType type,
                     const Date& today, int periodCount,
                     double matrix[MAX_PERIODS][EXPENSE_CATEGORY_COUNT]);

double rowTotal(const double matrix[][EXPENSE_CATEGORY_COUNT], int row);   // sums one period

// RECURSIVE sum of values[start..count-1].
double sumRecursive(const double values[], int start, int count);

// Percentage change from previous to current. Returns false if previous is 0.
bool   percentChange(double previous, double current, double& result);

const char* categoryName(ExpenseCategory category);   // "Fuel", "Oil", ...

#endif
