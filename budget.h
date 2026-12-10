#ifndef BUDGET_H
#define BUDGET_H

#include <stdbool.h>

#include "app_types.h"

BudgetResult budget_set(AppData *data, int year, int month,
                        long long amount_cents);
BudgetResult budget_get(const AppData *data, int year, int month,
                        Budget *budget);
BudgetResult budget_calculate_status(const Budget *budget,
                                     long long expenses_cents,
                                     BudgetStatusInfo *status);
const char *budget_result_message(BudgetResult result);
const char *budget_health_name(BudgetHealth health);

#endif
