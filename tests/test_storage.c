#include "storage.h"
#include "budget.h"
#include "transaction.h"

#include <stdio.h>
#include <string.h>

#define TEST_TRANSACTIONS "dd3_test_transactions.dat"
#define TEST_BUDGETS "dd3_test_budgets.dat"
#define CORRUPT_TRANSACTIONS "dd3_corrupt_transactions.dat"
#define CORRUPT_BUDGETS "dd3_corrupt_budgets.dat"

static int tests_run;
static int tests_failed;

static void expect_storage(const char *name, StorageResult expected,
                           StorageResult actual)
{
    bool passed = expected == actual;
    ++tests_run;
    if (!passed) ++tests_failed;
    (void)printf("%-38s | Expected: %-28s | Actual: %-28s | %s\n",
                 name, storage_result_message(expected),
                 storage_result_message(actual), passed ? "PASS" : "FAIL");
}

static void expect_bool(const char *name, bool expected, bool actual)
{
    bool passed = expected == actual;
    ++tests_run;
    if (!passed) ++tests_failed;
    (void)printf("%-38s | Expected: %-5s | Actual: %-5s | %s\n",
                 name, expected ? "true" : "false",
                 actual ? "true" : "false", passed ? "PASS" : "FAIL");
}

static void clean_test_files(void)
{
    (void)remove(TEST_TRANSACTIONS);
    (void)remove(TEST_BUDGETS);
    (void)remove("dd3_test_transactions.dat.tmp");
    (void)remove("dd3_test_budgets.dat.tmp");
    (void)remove(CORRUPT_TRANSACTIONS);
    (void)remove(CORRUPT_BUDGETS);
}

int main(void)
{
    AppData original;
    AppData loaded;
    Transaction record;
    Budget budget;
    FILE *file;

    puts("DATA PERSISTENCE TESTS");
    clean_test_files();
    transaction_data_init(&original);
    transaction_data_init(&loaded);

    expect_storage("Missing files load as empty data", STORAGE_RESULT_OK,
                   storage_load(&loaded, TEST_TRANSACTIONS, TEST_BUDGETS));
    expect_bool("Missing-file load has no records", true,
                loaded.transaction_count == 0U && loaded.budget_count == 0U);

    expect_bool("Add transaction with reserved characters", true,
                transaction_add(&original, TRANSACTION_EXPENSE, 2550LL,
                                CATEGORY_FOOD, (Date){2026, 11, 23},
                                "Lunch | 20% off", NULL) == TRANSACTION_RESULT_OK);
    expect_bool("Add transaction with empty description", true,
                transaction_add(&original, TRANSACTION_INCOME, 50000LL,
                                CATEGORY_ALLOWANCE, (Date){2026, 11, 1},
                                "", NULL) == TRANSACTION_RESULT_OK);
    expect_bool("Set budget before saving", true,
                budget_set(&original, 2026, 11, 150000LL) == BUDGET_RESULT_OK);

    expect_storage("Save transactions and budgets", STORAGE_RESULT_OK,
                   storage_save(&original, TEST_TRANSACTIONS, TEST_BUDGETS));
    expect_storage("Reload saved data", STORAGE_RESULT_OK,
                   storage_load(&loaded, TEST_TRANSACTIONS, TEST_BUDGETS));
    expect_bool("Transaction count restored", true,
                loaded.transaction_count == 2U);
    expect_bool("Budget count restored", true, loaded.budget_count == 1U);
    expect_bool("Retrieve restored transaction", true,
                transaction_get(&loaded, 1, &record) == TRANSACTION_RESULT_OK);
    expect_bool("Escaped description restored exactly", true,
                strcmp(record.description, "Lunch | 20% off") == 0);
    expect_bool("Empty description restored", true,
                transaction_get(&loaded, 2, &record) == TRANSACTION_RESULT_OK &&
                record.description[0] == '\0');
    expect_bool("Restored next ID continues sequence", true,
                transaction_add(&loaded, TRANSACTION_EXPENSE, 100LL,
                                CATEGORY_FOOD, (Date){2026, 11, 24}, "Next", NULL)
                    == TRANSACTION_RESULT_OK &&
                loaded.transactions[2].id == 3);
    expect_bool("Restored budget amount", true,
                budget_get(&loaded, 2026, 11, &budget) == BUDGET_RESULT_OK &&
                budget.amount_cents == 150000LL);

    file = fopen(CORRUPT_TRANSACTIONS, "w");
    if (file != NULL) {
        (void)fputs("NOT_A_VALID_HEADER\n", file);
        (void)fclose(file);
    }
    file = fopen(CORRUPT_BUDGETS, "w");
    if (file != NULL) {
        (void)fputs("PETR_BUDGETS_V1\n", file);
        (void)fclose(file);
    }
    transaction_data_init(&loaded);
    expect_storage("Reject corrupt transaction header", STORAGE_RESULT_INVALID_FORMAT,
                   storage_load(&loaded, CORRUPT_TRANSACTIONS, CORRUPT_BUDGETS));
    expect_bool("Failed load leaves destination unchanged", true,
                loaded.transaction_count == 0U && loaded.budget_count == 0U);

    expect_storage("Reject null save argument", STORAGE_RESULT_INVALID_ARGUMENT,
                   storage_save(NULL, TEST_TRANSACTIONS, TEST_BUDGETS));

    clean_test_files();
    (void)printf("Tests run: %d | Passed: %d | Failed: %d\n",
                 tests_run, tests_run - tests_failed, tests_failed);
    return (tests_failed == 0) ? 0 : 1;
}
