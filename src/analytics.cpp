#include "analytics.h"
#include "datetime_utils.h"

// Return the first day of the requested calendar period.
Date periodStart(const Date& today, PeriodType type, int periodsBack) {
    if (periodsBack < 0 || !isValidDate(today)) return today;
    if (type == PERIOD_WEEK) return addDays(today, -weekdayOf(today) - 7 * periodsBack);
    Date result = {1, today.month, today.year};
    for (int i = 0; i < periodsBack; ++i) {
        if (--result.month == 0) { result.month = 12; --result.year; }
    }
    return result;
}

Date periodEnd(const Date& today, PeriodType type, int periodsBack) {
    Date start = periodStart(today, type, periodsBack);
    if (type == PERIOD_WEEK) return addDays(start, 6);
    start.day = daysInMonth(start.month, start.year);
    return start;
}

static bool inRange(const Date& date, const Date& from, const Date& to) {
    return compareDates(date, from) >= 0 && compareDates(date, to) <= 0;
}

double totalForCategory(const Database& db, int vehicleId, ExpenseCategory category,
                        const Date& from, const Date& to) {
    double total = 0;
    if (category == EXPENSE_FUEL) {
        for (int i = 0; i < db.fuelLogCount; ++i) {
            const FuelLog& f = db.fuelLogs[i];
            if (f.vehicleId == vehicleId && inRange(f.date, from, to))
                total += f.litres * f.pricePerLitre;
        }
    }
    for (int i = 0; i < db.serviceRecordCount; ++i) {
        const ServiceRecord& s = db.serviceRecords[i];
        ExpenseCategory mapped = s.type == SERVICE_FILTER_CHANGE ? EXPENSE_FILTER : EXPENSE_OIL;
        if (s.vehicleId == vehicleId && mapped == category && inRange(s.date, from, to))
            total += s.cost;
    }
    for (int i = 0; i < db.expenseCount; ++i) {
        const Expense& e = db.expenses[i];
        if (e.vehicleId == vehicleId && e.category == category && inRange(e.date, from, to))
            total += e.amount;
    }
    return total;
}

void buildCostMatrix(const Database& db, int vehicleId, PeriodType type,
                     const Date& today, int periodCount,
                     double matrix[MAX_PERIODS][EXPENSE_CATEGORY_COUNT]) {
    int count = periodCount < MAX_PERIODS ? periodCount : MAX_PERIODS;
    for (int row = 0; row < count; ++row) {
        Date from = periodStart(today, type, row);
        Date to = periodEnd(today, type, row);
        for (int col = 0; col < EXPENSE_CATEGORY_COUNT; ++col)
            matrix[row][col] = totalForCategory(db, vehicleId, static_cast<ExpenseCategory>(col), from, to);
    }
}

double rowTotal(const double matrix[][EXPENSE_CATEGORY_COUNT], int row) {
    double total = 0;
    for (int col = 0; col < EXPENSE_CATEGORY_COUNT; ++col) total += matrix[row][col];
    return total;
}

double sumRecursive(const double values[], int start, int count) {
    if (start >= count) return 0;
    return values[start] + sumRecursive(values, start + 1, count);
}

bool percentChange(double previous, double current, double& result) {
    if (previous == 0) return false;
    result = (current - previous) / previous * 100;
    return true;
}

const char* categoryName(ExpenseCategory category) {
    switch (category) {
        case EXPENSE_FUEL: return "Fuel";
        case EXPENSE_OIL: return "Oil";
        case EXPENSE_FILTER: return "Filter";
        case EXPENSE_REPAIR: return "Repair";
        case EXPENSE_OTHER: return "Other";
        default: return "Unknown";
    }
}