#include "budget.h"
#include "transaction.h"

#include <stdio.h>

static int tests_run;
static int tests_failed;

static void expect_budget_result(const char *name, BudgetResult expected,
                                 BudgetResult actual)
{
    bool passed = (expected == actual);
    ++tests_run;
    if (!passed) ++tests_failed;
    (void)printf("%-38s | Expected: %-28s | Actual: %-28s | %s\n",
                 name, budget_result_message(expected),
                 budget_result_message(actual), passed ? "PASS" : "FAIL");
}

static void expect_health(const char *name, BudgetHealth expected,
                          BudgetHealth actual)
{
    bool passed = expected == actual;
    ++tests_run;
    if (!passed) ++tests_failed;
    (void)printf("%-38s | Expected: %-10s | Actual: %-10s | %s\n",
                 name, budget_health_name(expected), budget_health_name(actual),
                 passed ? "PASS" : "FAIL");
}

static void expect_ll(const char *name, long long expected, long long actual)
{
    bool passed = expected == actual;
    ++tests_run;
    if (!passed) ++tests_failed;
    (void)printf("%-38s | Expected: %-12lld | Actual: %-12lld | %s\n",
                 name, expected, actual, passed ? "PASS" : "FAIL");
}

int main(void)
{
    AppData data;
    Budget budget;
    BudgetStatusInfo status;
    size_t index;

    puts("BUDGET MANAGEMENT TESTS");
    transaction_data_init(&data);

    expect_budget_result("Set valid November budget", BUDGET_RESULT_OK,
                         budget_set(&data, 2026, 11, 150000LL));
    expect_budget_result("Retrieve November budget", BUDGET_RESULT_OK,
                         budget_get(&data, 2026, 11, &budget));
    expect_ll("Retrieved budget cents", 150000LL, budget.amount_cents);
    expect_budget_result("Update existing month budget", BUDGET_RESULT_OK,
                         budget_set(&data, 2026, 11, 200000LL));
    expect_ll("Updating does not add duplicate", 1LL, (long long)data.budget_count);
    expect_budget_result("Get updated budget", BUDGET_RESULT_OK,
                         budget_get(&data, 2026, 11, &budget));
    expect_ll("Updated budget value", 200000LL, budget.amount_cents);

    expect_budget_result("Reject invalid month", BUDGET_RESULT_INVALID_MONTH,
                         budget_set(&data, 2026, 13, 10000LL));
    expect_budget_result("Reject zero budget", BUDGET_RESULT_INVALID_AMOUNT,
                         budget_set(&data, 2026, 12, 0LL));
    expect_budget_result("Reject negative budget", BUDGET_RESULT_INVALID_AMOUNT,
                         budget_set(&data, 2026, 12, -1LL));
    expect_budget_result("Report missing budget", BUDGET_RESULT_NOT_FOUND,
                         budget_get(&data, 2026, 12, &budget));

    expect_budget_result("Calculate healthy status", BUDGET_RESULT_OK,
                         budget_calculate_status(&budget, 100000LL, &status));
    expect_health("Below 80 percent is healthy", BUDGET_HEALTH_HEALTHY,
                  status.health);
    expect_ll("Healthy remaining amount", 100000LL, status.remaining_cents);

    expect_budget_result("Calculate warning boundary", BUDGET_RESULT_OK,
                         budget_calculate_status(&budget, 160000LL, &status));
    expect_health("Exactly 80 percent is warning", BUDGET_HEALTH_WARNING,
                  status.health);
    expect_budget_result("Calculate near-limit warning", BUDGET_RESULT_OK,
                         budget_calculate_status(&budget, 199999LL, &status));
    expect_health("Below 100 percent is warning", BUDGET_HEALTH_WARNING,
                  status.health);
    expect_budget_result("Calculate exact budget use", BUDGET_RESULT_OK,
                         budget_calculate_status(&budget, 200000LL, &status));
    expect_health("Exactly 100 percent is exceeded", BUDGET_HEALTH_EXCEEDED,
                  status.health);
    expect_ll("Exact budget has zero remaining", 0LL, status.remaining_cents);
    expect_budget_result("Calculate overspending", BUDGET_RESULT_OK,
                         budget_calculate_status(&budget, 225000LL, &status));
    expect_health("Over 100 percent is exceeded", BUDGET_HEALTH_EXCEEDED,
                  status.health);
    expect_ll("Overspending is negative remaining", -25000LL,
              status.remaining_cents);
    expect_budget_result("Reject negative expenses", BUDGET_RESULT_INVALID_AMOUNT,
                         budget_calculate_status(&budget, -1LL, &status));
    expect_budget_result("Reject null status output", BUDGET_RESULT_INVALID_ARGUMENT,
                         budget_calculate_status(&budget, 100LL, NULL));

    transaction_data_init(&data);
    for (index = 0U; index < MAX_BUDGETS; ++index) {
        int year = 1900 + (int)(index / 12U);
        int month = 1 + (int)(index % 12U);
        if (budget_set(&data, year, month, 100LL) != BUDGET_RESULT_OK) break;
    }
    expect_ll("Fill budget capacity", (long long)MAX_BUDGETS,
              (long long)data.budget_count);
    expect_budget_result("Reject budget beyond capacity", BUDGET_RESULT_CAPACITY_REACHED,
                         budget_set(&data, 2000, 1, 100LL));

    (void)printf("Tests run: %d | Passed: %d | Failed: %d\n",
                 tests_run, tests_run - tests_failed, tests_failed);
    return (tests_failed == 0) ? 0 : 1;
}
