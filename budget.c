#include "budget.h"

#include <stddef.h>

static bool valid_month(int year, int month)
{
    return year >= 1900 && year <= 9999 && month >= 1 && month <= 12;
}

static size_t find_budget_index(const AppData *data, int year, int month)
{
    size_t index;
    for (index = 0U; index < data->budget_count; ++index) {
        if (data->budgets[index].year == year &&
            data->budgets[index].month == month) {
            return index;
        }
    }
    return data->budget_count;
}

BudgetResult budget_set(AppData *data, int year, int month,
                        long long amount_cents)
{
    size_t index;

    if (data == NULL || data->budget_count > MAX_BUDGETS) {
        return BUDGET_RESULT_INVALID_ARGUMENT;
    }
    if (!valid_month(year, month)) {
        return BUDGET_RESULT_INVALID_MONTH;
    }
    if (amount_cents <= 0LL) {
        return BUDGET_RESULT_INVALID_AMOUNT;
    }

    index = find_budget_index(data, year, month);
    if (index < data->budget_count) {
        data->budgets[index].amount_cents = amount_cents;
        return BUDGET_RESULT_OK;
    }
    if (data->budget_count >= MAX_BUDGETS) {
        return BUDGET_RESULT_CAPACITY_REACHED;
    }

    data->budgets[data->budget_count].year = year;
    data->budgets[data->budget_count].month = month;
    data->budgets[data->budget_count].amount_cents = amount_cents;
    ++data->budget_count;
    return BUDGET_RESULT_OK;
}

BudgetResult budget_get(const AppData *data, int year, int month,
                        Budget *budget)
{
    size_t index;

    if (data == NULL || budget == NULL || data->budget_count > MAX_BUDGETS) {
        return BUDGET_RESULT_INVALID_ARGUMENT;
    }
    if (!valid_month(year, month)) {
        return BUDGET_RESULT_INVALID_MONTH;
    }

    index = find_budget_index(data, year, month);
    if (index == data->budget_count) {
        return BUDGET_RESULT_NOT_FOUND;
    }
    *budget = data->budgets[index];
    return BUDGET_RESULT_OK;
}

BudgetResult budget_calculate_status(const Budget *budget,
                                     long long expenses_cents,
                                     BudgetStatusInfo *status)
{
    BudgetStatusInfo calculated;

    if (budget == NULL || status == NULL) {
        return BUDGET_RESULT_INVALID_ARGUMENT;
    }
    if (!valid_month(budget->year, budget->month)) {
        return BUDGET_RESULT_INVALID_MONTH;
    }
    if (budget->amount_cents <= 0LL || expenses_cents < 0LL) {
        return BUDGET_RESULT_INVALID_AMOUNT;
    }

    calculated.budget_cents = budget->amount_cents;
    calculated.expenses_cents = expenses_cents;
    calculated.remaining_cents = budget->amount_cents - expenses_cents;
    calculated.usage_percent =
        ((long double)expenses_cents / (long double)budget->amount_cents) * 100.0L;

    if (expenses_cents >= budget->amount_cents) {
        calculated.health = BUDGET_HEALTH_EXCEEDED;
    } else if (calculated.usage_percent >= 80.0L) {
        calculated.health = BUDGET_HEALTH_WARNING;
    } else {
        calculated.health = BUDGET_HEALTH_HEALTHY;
    }

    *status = calculated;
    return BUDGET_RESULT_OK;
}

const char *budget_result_message(BudgetResult result)
{
    switch (result) {
        case BUDGET_RESULT_OK: return "Success";
        case BUDGET_RESULT_INVALID_ARGUMENT: return "Invalid argument";
        case BUDGET_RESULT_INVALID_MONTH: return "Invalid month";
        case BUDGET_RESULT_INVALID_AMOUNT: return "Budget and expense values must be positive or zero as appropriate";
        case BUDGET_RESULT_CAPACITY_REACHED: return "Budget capacity reached";
        case BUDGET_RESULT_NOT_FOUND: return "No budget found for this month";
        default: return "Unknown budget error";
    }
}

const char *budget_health_name(BudgetHealth health)
{
    switch (health) {
        case BUDGET_HEALTH_NO_BUDGET: return "NO BUDGET";
        case BUDGET_HEALTH_HEALTHY: return "HEALTHY";
        case BUDGET_HEALTH_WARNING: return "WARNING";
        case BUDGET_HEALTH_EXCEEDED: return "EXCEEDED";
        default: return "UNKNOWN";
    }
}
