#ifndef REPORT_H
#define REPORT_H

#include <stdbool.h>

#include "app_types.h"

/* Calculate one month's income, expenses and transaction count. */
bool report_monthly_summary(const AppData *data, int year, int month,
                            MonthlyReport *summary);

/* Return all eight expense-category totals in enum order. */
bool report_expense_categories(const AppData *data, int year, int month,
                               CategoryTotal totals[EXPENSE_CATEGORY_COUNT],
                               long long *total_expenses_cents);

#endif
