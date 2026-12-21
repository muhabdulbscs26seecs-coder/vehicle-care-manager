// analytics.cpp - M5: expense totals per week/month and period comparisons.
// Owner: Ch M. Arham Imran. No cin / cout in this file: ui.cpp prints the results.

#include "analytics.h"
#include "datetime_utils.h"
#include "fuel.h"

// ---------------------------------------------------------------
// Part 1: the first and last day of a week or month
// ---------------------------------------------------------------

// Returns the Monday of the week that is 'weeksBack' weeks before the week of 'today'.
static Date weekStart(const Date& today, int weeksBack) {
    // weekdayOf gives 0 for Monday ... 6 for Sunday, so going back that many days lands on Monday.
    int daysBackToMonday = weekdayOf(today);
    return addDays(today, -daysBackToMonday - 7 * weeksBack);
}

// Returns the 1st day of the month that is 'monthsBack' months before the month of 'today'.
static Date monthStart(const Date& today, int monthsBack) {
    Date result = {1, today.month, today.year};

    for (int i = 0; i < monthsBack; ++i) {
        result.month--;
        if (result.month == 0) {        // went back past January: use December of last year
            result.month = 12;
            result.year--;
        }
    }
    return result;
}

// Returns the first day of the period: periodsBack = 0 is the current week/month,
// 1 is the previous one, and so on. Bad input (negative periodsBack or an invalid date)
// returns 'today' unchanged. Weeks start on Monday.
Date periodStart(const Date& today, PeriodType type, int periodsBack) {
    if (periodsBack < 0 || !isValidDate(today)) {
        return today;
    }
    if (type == PERIOD_WEEK) {
        return weekStart(today, periodsBack);
    }
    return monthStart(today, periodsBack);
}

// Returns the last day of the same period: 6 days after the start of a week,
// or the last day of the month for a month.
Date periodEnd(const Date& today, PeriodType type, int periodsBack) {
    Date start = periodStart(today, type, periodsBack);

    if (type == PERIOD_WEEK) {
        return addDays(start, 6);
    }
    start.day = daysInMonth(start.month, start.year);
    return start;
}

// ---------------------------------------------------------------
// Part 2: adding up the money of one category
// ---------------------------------------------------------------

// Returns true if 'date' is on or after 'from' and on or before 'to'.
static bool inRange(const Date& date, const Date& from, const Date& to) {
    return compareDates(date, from) >= 0 && compareDates(date, to) <= 0;
}

// Maps a service record to the expense category its cost belongs to.
// Filter changes count as "Filter"; oil changes and oil checks both count as "Oil".
static ExpenseCategory categoryOfService(ServiceType type) {
    if (type == SERVICE_FILTER_CHANGE) {
        return EXPENSE_FILTER;
    }
    return EXPENSE_OIL;
}

// Adds the cost of this vehicle's refuels inside the date range to 'total'.
static void addFuelCosts(const Database& db, int vehicleId, const Date& from, const Date& to,
                         double& total) {
    for (int i = 0; i < db.fuelLogCount; ++i) {
        const FuelLog& log = db.fuelLogs[i];
        if (log.vehicleId == vehicleId && inRange(log.date, from, to)) {
            total += fuelLogCost(log);
        }
    }
}

// Adds the cost of this vehicle's service records inside the date range to 'total',
// but only the records whose category (see categoryOfService) matches 'category'.
static void addServiceCosts(const Database& db, int vehicleId, ExpenseCategory category,
                            const Date& from, const Date& to, double& total) {
    for (int i = 0; i < db.serviceRecordCount; ++i) {
        const ServiceRecord& record = db.serviceRecords[i];
        if (record.vehicleId == vehicleId && categoryOfService(record.type) == category
            && inRange(record.date, from, to)) {
            total += record.cost;
        }
    }
}

// Adds this vehicle's separately entered expenses (of this category, inside the range) to 'total'.
static void addOtherExpenses(const Database& db, int vehicleId, ExpenseCategory category,
                             const Date& from, const Date& to, double& total) {
    for (int i = 0; i < db.expenseCount; ++i) {
        const Expense& expense = db.expenses[i];
        if (expense.vehicleId == vehicleId && expense.category == category
            && inRange(expense.date, from, to)) {
            total += expense.amount;
        }
    }
}

// Total money spent by one vehicle in one category between two dates (both included).
// It adds up three sources: refuels (only for the Fuel category), service records and expenses.
double totalForCategory(const Database& db, int vehicleId, ExpenseCategory category,
                        const Date& from, const Date& to) {
    double total = 0;

    if (category == EXPENSE_FUEL) {
        addFuelCosts(db, vehicleId, from, to, total);
    }
    addServiceCosts(db, vehicleId, category, from, to, total);
    addOtherExpenses(db, vehicleId, category, from, to, total);
    return total;
}

// ---------------------------------------------------------------
// Part 3: the cost table (matrix), totals and comparisons
// ---------------------------------------------------------------

// Fills a 2-D table: row 0 = current period, row 1 = the previous one, and so on;
// one column per expense category. 'periodCount' rows are filled (at most MAX_PERIODS).
void buildCostMatrix(const Database& db, int vehicleId, PeriodType type,
                     const Date& today, int periodCount,
                     double matrix[MAX_PERIODS][EXPENSE_CATEGORY_COUNT]) {
    int rowsToFill = periodCount;
    if (rowsToFill > MAX_PERIODS) {
        rowsToFill = MAX_PERIODS;
    }

    for (int row = 0; row < rowsToFill; ++row) {
        Date from = periodStart(today, type, row);
        Date to = periodEnd(today, type, row);

        for (int col = 0; col < EXPENSE_CATEGORY_COUNT; ++col) {
            ExpenseCategory category = static_cast<ExpenseCategory>(col);
            matrix[row][col] = totalForCategory(db, vehicleId, category, from, to);
        }
    }
}

// Adds up all the categories of one row of the cost table.
double rowTotal(const double matrix[][EXPENSE_CATEGORY_COUNT], int row) {
    double total = 0;

    for (int col = 0; col < EXPENSE_CATEGORY_COUNT; ++col) {
        total += matrix[row][col];
    }
    return total;
}

// RECURSIVE sum of values[start] ... values[count - 1].
// Each call adds one number and asks itself to add the rest; it stops when start reaches count.
double sumRecursive(const double values[], int start, int count) {
    if (start >= count) {
        return 0;
    }
    return values[start] + sumRecursive(values, start + 1, count);
}

// Calculates how much 'current' changed compared with 'previous', in percent, and puts it in
// 'result'. Returns false (nothing to compare with) when 'previous' is 0.
bool percentChange(double previous, double current, double& result) {
    if (previous == 0) {
        return false;
    }
    result = (current - previous) / previous * 100;
    return true;
}

// Returns the name of an expense category for display.
const char* categoryName(ExpenseCategory category) {
    switch (category) {
        case EXPENSE_FUEL:
            return "Fuel";
        case EXPENSE_OIL:
            return "Oil";
        case EXPENSE_FILTER:
            return "Filter";
        case EXPENSE_REPAIR:
            return "Repair";
        case EXPENSE_OTHER:
            return "Other";
        default:
            return "Unknown";
    }
}
