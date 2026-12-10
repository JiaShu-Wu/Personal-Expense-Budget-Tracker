#include "report.h"
#include "transaction.h"

#include <limits.h>
#include <stdio.h>

static int tests_run;
static int tests_failed;

static void expect_bool(const char *name, bool expected, bool actual)
{
    bool passed = (expected == actual);
    ++tests_run;
    if (!passed) ++tests_failed;
    (void)printf("%-38s | Expected: %-5s | Actual: %-5s | %s\n",
                 name, expected ? "true" : "false",
                 actual ? "true" : "false", passed ? "PASS" : "FAIL");
}

static void expect_ll(const char *name, long long expected, long long actual)
{
    bool passed = (expected == actual);
    ++tests_run;
    if (!passed) ++tests_failed;
    (void)printf("%-38s | Expected: %-12lld | Actual: %-12lld | %s\n",
                 name, expected, actual, passed ? "PASS" : "FAIL");
}

int main(void)
{
    AppData data;
    MonthlyReport summary;
    CategoryTotal totals[EXPENSE_CATEGORY_COUNT];
    long long category_expenses = -1LL;

    puts("MONTHLY REPORT TESTS");
    transaction_data_init(&data);

    expect_bool("Empty month summary", true,
                report_monthly_summary(&data, 2026, 11, &summary));
    expect_ll("Empty month income is zero", 0LL, summary.income_cents);
    expect_ll("Empty month expenses are zero", 0LL, summary.expenses_cents);
    expect_ll("Empty month count is zero", 0LL,
              (long long)summary.transaction_count);

    expect_bool("Add November salary", true,
                transaction_add(&data, TRANSACTION_INCOME, 250000LL,
                                 CATEGORY_SALARY, (Date){2026, 11, 1},
                                 "Salary", NULL) == TRANSACTION_RESULT_OK);
    expect_bool("Add November food", true,
                transaction_add(&data, TRANSACTION_EXPENSE, 40000LL,
                                 CATEGORY_FOOD, (Date){2026, 11, 2},
                                 "Food", NULL) == TRANSACTION_RESULT_OK);
    expect_bool("Add November transport", true,
                transaction_add(&data, TRANSACTION_EXPENSE, 15000LL,
                                 CATEGORY_TRANSPORT, (Date){2026, 11, 3},
                                 "Bus", NULL) == TRANSACTION_RESULT_OK);
    expect_bool("Add December expense", true,
                transaction_add(&data, TRANSACTION_EXPENSE, 9900LL,
                                 CATEGORY_FOOD, (Date){2026, 12, 1},
                                 "December", NULL) == TRANSACTION_RESULT_OK);

    expect_bool("Calculate November report", true,
                report_monthly_summary(&data, 2026, 11, &summary));
    expect_ll("November income total", 250000LL, summary.income_cents);
    expect_ll("November expense total", 55000LL, summary.expenses_cents);
    expect_ll("November record count", 3LL,
              (long long)summary.transaction_count);
    expect_bool("Calculate category breakdown", true,
                report_expense_categories(&data, 2026, 11, totals,
                                          &category_expenses));
    expect_ll("Category expense total", 55000LL, category_expenses);
    expect_ll("Food category total", 40000LL, totals[0].amount_cents);
    expect_ll("Transport category total", 15000LL, totals[1].amount_cents);
    expect_ll("Other category total is zero", 0LL, totals[7].amount_cents);
    expect_bool("Reject invalid report month", false,
                report_monthly_summary(&data, 2026, 13, &summary));
    expect_bool("Reject null report output", false,
                report_monthly_summary(&data, 2026, 11, NULL));

    transaction_data_init(&data);
    expect_bool("Add maximum income", true,
                transaction_add(&data, TRANSACTION_INCOME, LLONG_MAX,
                                 CATEGORY_SALARY, (Date){2026, 11, 1}, "Max", NULL)
                    == TRANSACTION_RESULT_OK);
    expect_bool("Add another income for overflow", true,
                transaction_add(&data, TRANSACTION_INCOME, 1LL,
                                 CATEGORY_SALARY, (Date){2026, 11, 2}, "Overflow", NULL)
                    == TRANSACTION_RESULT_OK);
    expect_bool("Detect report sum overflow", false,
                report_monthly_summary(&data, 2026, 11, &summary));

    (void)printf("Tests run: %d | Passed: %d | Failed: %d\n",
                 tests_run, tests_run - tests_failed, tests_failed);
    return (tests_failed == 0) ? 0 : 1;
}
