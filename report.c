#include "report.h"

#include <limits.h>
#include <stddef.h>

static bool valid_month(int year, int month)
{
    return year >= 1900 && year <= 9999 && month >= 1 && month <= 12;
}

static bool add_without_overflow(long long *total, long long value)
{
    if (total == NULL || value < 0LL || *total > LLONG_MAX - value) {
        return false;
    }
    *total += value;
    return true;
}

bool report_monthly_summary(const AppData *data, int year, int month,
                            MonthlyReport *summary)
{
    size_t index;
    MonthlyReport calculated = {0LL, 0LL, 0U};

    if (data == NULL || summary == NULL ||
        data->transaction_count > MAX_TRANSACTIONS ||
        !valid_month(year, month)) {
        return false;
    }

    for (index = 0U; index < data->transaction_count; ++index) {
        const Transaction *transaction = &data->transactions[index];
        if (transaction->date.year != year || transaction->date.month != month) {
            continue;
        }
        if (transaction->amount_cents <= 0LL) {
            return false;
        }
        if (transaction->type == TRANSACTION_INCOME) {
            if (!add_without_overflow(&calculated.income_cents,
                                      transaction->amount_cents)) {
                return false;
            }
        } else if (transaction->type == TRANSACTION_EXPENSE) {
            if (!add_without_overflow(&calculated.expenses_cents,
                                      transaction->amount_cents)) {
                return false;
            }
        } else {
            return false;
        }
        ++calculated.transaction_count;
    }

    *summary = calculated;
    return true;
}

bool report_expense_categories(const AppData *data, int year, int month,
                               CategoryTotal totals[EXPENSE_CATEGORY_COUNT],
                               long long *total_expenses_cents)
{
    size_t index;
    size_t category_index;
    CategoryTotal calculated[EXPENSE_CATEGORY_COUNT];
    long long total = 0LL;

    if (data == NULL || totals == NULL || total_expenses_cents == NULL ||
        data->transaction_count > MAX_TRANSACTIONS ||
        !valid_month(year, month)) {
        return false;
    }

    for (category_index = 0U; category_index < EXPENSE_CATEGORY_COUNT;
         ++category_index) {
        calculated[category_index].category =
            (Category)(CATEGORY_FOOD + (int)category_index);
        calculated[category_index].amount_cents = 0LL;
    }

    for (index = 0U; index < data->transaction_count; ++index) {
        const Transaction *transaction = &data->transactions[index];
        if (transaction->date.year != year || transaction->date.month != month ||
            transaction->type != TRANSACTION_EXPENSE) {
            continue;
        }
        if (transaction->category < CATEGORY_FOOD ||
            transaction->category > CATEGORY_EXPENSE_OTHER ||
            transaction->amount_cents <= 0LL) {
            return false;
        }
        category_index = (size_t)(transaction->category - CATEGORY_FOOD);
        if (!add_without_overflow(&calculated[category_index].amount_cents,
                                  transaction->amount_cents) ||
            !add_without_overflow(&total, transaction->amount_cents)) {
            return false;
        }
    }

    for (category_index = 0U; category_index < EXPENSE_CATEGORY_COUNT;
         ++category_index) {
        totals[category_index] = calculated[category_index];
    }
    *total_expenses_cents = total;
    return true;
}
