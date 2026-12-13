// analytics.cpp - M5. Owner: Ch M. Arham Imran.
#include "analytics.h"
#include "datetime_utils.h"

Date periodStart(const Date& today, PeriodType type, int periodsBack) {
    // TODO: week = go back to Monday then 7 * periodsBack days; month = first day of the month
    return today;
}

Date periodEnd(const Date& today, PeriodType type, int periodsBack) {
    // TODO: last day of the same period
    return today;
}

double totalForCategory(const Database& db, int vehicleId, ExpenseCategory category,
                        const Date& from, const Date& to) {
    // TODO: fuel from fuel logs, oil / filter from service records, others from expenses
    return 0.0;
}

void buildCostMatrix(const Database& db, int vehicleId, PeriodType type,
                     const Date& today, int periodCount,
                     double matrix[MAX_PERIODS][EXPENSE_CATEGORY_COUNT]) {
    // TODO: nested loops: period (row) x category (column) using totalForCategory
}

double rowTotal(const double matrix[][EXPENSE_CATEGORY_COUNT], int row) {
    // TODO: sum the columns of one row
    return 0.0;
}

double sumRecursive(const double values[], int start, int count) {
    // TODO: base case start >= count; otherwise values[start] + sumRecursive(start + 1)
    return 0.0;
}

bool percentChange(double previous, double current, double& result) {
    // TODO: ((current - previous) / previous) * 100, false if previous == 0
    return false;
}

const char* categoryName(ExpenseCategory category) {
    // TODO: switch returning "Fuel", "Oil", "Filter", "Repair", "Other"
    return "";
}
