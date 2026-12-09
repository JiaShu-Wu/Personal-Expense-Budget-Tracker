#include "transaction.h"
#include "validation.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

static int tests_run;
static int tests_failed;

static void expect_result(const char *name,
                          TransactionResult expected,
                          TransactionResult actual)
{
    int passed = (expected == actual);
    ++tests_run;
    if (!passed) {
        ++tests_failed;
    }
    (void)printf("%-38s | Expected: %-34s | Actual: %-34s | %s\n",
                 name, transaction_result_message(expected),
                 transaction_result_message(actual), passed ? "PASS" : "FAIL");
}

static void expect_bool(const char *name, int expected, int actual)
{
    int passed = (expected == actual);
    ++tests_run;
    if (!passed) {
        ++tests_failed;
    }
    (void)printf("%-38s | Expected: %-5s | Actual: %-5s | %s\n",
                 name, expected ? "true" : "false",
                 actual ? "true" : "false", passed ? "PASS" : "FAIL");
}

static void expect_int(const char *name, long long expected, long long actual)
{
    int passed = (expected == actual);
    ++tests_run;
    if (!passed) {
        ++tests_failed;
    }
    (void)printf("%-38s | Expected: %-8lld | Actual: %-8lld | %s\n",
                 name, expected, actual, passed ? "PASS" : "FAIL");
}

int main(void)
{
    AppData data;
    AppData edge_data;
    Transaction record;
    TransactionResult result;
    TransactionFilter filter = {0};
    int created_id = 0;
    int matched_ids[4] = {0};
    size_t matched_count = 0U;
    long long parsed_cents = 0LL;
    Date parsed_date;
    char long_description[DESCRIPTION_CAPACITY + 1U];
    char maximum_valid_description[DESCRIPTION_CAPACITY];
    size_t index;

    puts("TRANSACTION AND VALIDATION TESTS");
    puts("------------------------------------------------------------------------------------------------");

    transaction_data_init(&data);
    expect_int("Initial transaction count", 0, (long long)data.transaction_count);
    expect_int("Initial next transaction ID", 1, data.next_transaction_id);

    result = transaction_add(&data, TRANSACTION_INCOME, 250000LL,
                             CATEGORY_ALLOWANCE, (Date){2026, 11, 23},
                             "Monthly allowance", &created_id);
    expect_result("Add valid income", TRANSACTION_RESULT_OK, result);
    expect_int("First generated transaction ID", 1, created_id);

    result = transaction_get(&data, created_id, &record);
    expect_result("Retrieve existing transaction", TRANSACTION_RESULT_OK, result);
    expect_int("Retrieved income amount in cents", 250000LL, record.amount_cents);
    expect_bool("Retrieved description matches", 1,
                strcmp(record.description, "Monthly allowance") == 0);

    result = transaction_add(&data, TRANSACTION_EXPENSE, 2550LL,
                             CATEGORY_FOOD, (Date){2026, 11, 23},
                             "Lunch", &created_id);
    expect_result("Add valid expense", TRANSACTION_RESULT_OK, result);
    expect_int("Second generated transaction ID", 2, created_id);

    expect_result("Reject zero amount", TRANSACTION_RESULT_INVALID_AMOUNT,
                  transaction_add(&data, TRANSACTION_EXPENSE, 0LL,
                                  CATEGORY_FOOD, (Date){2026, 11, 23}, "", NULL));
    expect_result("Reject negative amount", TRANSACTION_RESULT_INVALID_AMOUNT,
                  transaction_add(&data, TRANSACTION_EXPENSE, -1LL,
                                  CATEGORY_FOOD, (Date){2026, 11, 23}, "", NULL));
    expect_result("Reject category/type mismatch", TRANSACTION_RESULT_INVALID_CATEGORY,
                  transaction_add(&data, TRANSACTION_INCOME, 100LL,
                                  CATEGORY_FOOD, (Date){2026, 11, 23}, "", NULL));
    expect_result("Reject invalid calendar date", TRANSACTION_RESULT_INVALID_DATE,
                  transaction_add(&data, TRANSACTION_EXPENSE, 100LL,
                                  CATEGORY_FOOD, (Date){2027, 2, 29}, "", NULL));

    memset(long_description, 'X', sizeof(long_description));
    long_description[DESCRIPTION_CAPACITY] = '\0';
    expect_result("Reject overlong description", TRANSACTION_RESULT_DESCRIPTION_TOO_LONG,
                  transaction_add(&data, TRANSACTION_EXPENSE, 100LL,
                                  CATEGORY_FOOD, (Date){2026, 11, 23},
                                  long_description, NULL));

    transaction_data_init(&edge_data);
    memset(maximum_valid_description, 'D', DESCRIPTION_CAPACITY - 1U);
    maximum_valid_description[DESCRIPTION_CAPACITY - 1U] = '\0';
    expect_result("Accept maximum-length description", TRANSACTION_RESULT_OK,
                  transaction_add(&edge_data, TRANSACTION_EXPENSE, 100LL,
                                  CATEGORY_FOOD, (Date){2026, 11, 23},
                                  maximum_valid_description, NULL));
    expect_result("Retrieve maximum-length description", TRANSACTION_RESULT_OK,
                  transaction_get(&edge_data, 1, &record));
    expect_int("Maximum description length is preserved",
               (long long)(DESCRIPTION_CAPACITY - 1U),
               (long long)strlen(record.description));

    expect_result("Reject missing transaction ID", TRANSACTION_RESULT_NOT_FOUND,
                  transaction_get(&data, 999, &record));
    expect_result("Update existing transaction", TRANSACTION_RESULT_OK,
                  transaction_update(&data, 1, TRANSACTION_INCOME, 300000LL,
                                     CATEGORY_SALARY, (Date){2026, 11, 24},
                                     "Updated salary"));
    expect_result("Retrieve updated transaction", TRANSACTION_RESULT_OK,
                  transaction_get(&data, 1, &record));
    expect_int("Update preserves transaction ID", 1, record.id);
    expect_int("Updated amount in cents", 300000LL, record.amount_cents);
    expect_result("Reject update with invalid date", TRANSACTION_RESULT_INVALID_DATE,
                  transaction_update(&data, 1, TRANSACTION_INCOME, 100LL,
                                     CATEGORY_SALARY, (Date){2026, 2, 30}, "Bad date"));
    expect_result("Invalid update leaves record unchanged", TRANSACTION_RESULT_OK,
                  transaction_get(&data, 1, &record));
    expect_int("Atomic update preserves old amount", 300000LL, record.amount_cents);

    expect_result("Reject edit of missing ID", TRANSACTION_RESULT_NOT_FOUND,
                  transaction_update(&data, 999, TRANSACTION_INCOME, 100LL,
                                     CATEGORY_SALARY, (Date){2026, 11, 23}, "Missing"));
    expect_result("Delete existing transaction", TRANSACTION_RESULT_OK,
                  transaction_delete(&data, 2));
    expect_int("Delete decrements record count", 1, (long long)data.transaction_count);
    expect_result("Deleted transaction cannot be retrieved", TRANSACTION_RESULT_NOT_FOUND,
                  transaction_get(&data, 2, &record));
    expect_result("Reject deletion of missing ID", TRANSACTION_RESULT_NOT_FOUND,
                  transaction_delete(&data, 2));

    result = transaction_add(&data, TRANSACTION_EXPENSE, 4000LL,
                             CATEGORY_FOOD, (Date){2026, 11, 25}, "Dinner", NULL);
    expect_result("Add second November expense", TRANSACTION_RESULT_OK, result);
    result = transaction_add(&data, TRANSACTION_EXPENSE, 9000LL,
                             CATEGORY_TRANSPORT, (Date){2026, 12, 1}, "Taxi", NULL);
    expect_result("Add December expense", TRANSACTION_RESULT_OK, result);

    filter.use_month = true;
    filter.year = 2026;
    filter.month = 11;
    result = transaction_filter(&data, &filter, matched_ids, 4U, &matched_count);
    expect_result("Filter records by month", TRANSACTION_RESULT_OK, result);
    expect_int("November filter returns two records", 2, (long long)matched_count);
    expect_result("Reject filter output capacity too small", TRANSACTION_RESULT_CAPACITY_REACHED,
                  transaction_filter(&data, &filter, matched_ids, 1U, &matched_count));

    filter.use_type = true;
    filter.type = TRANSACTION_EXPENSE;
    filter.use_category = true;
    filter.category = CATEGORY_FOOD;
    result = transaction_filter(&data, &filter, matched_ids, 4U, &matched_count);
    expect_result("Filter by month, type and category", TRANSACTION_RESULT_OK, result);
    expect_int("Combined filter returns one record", 1, (long long)matched_count);

    filter.category = CATEGORY_SALARY;
    expect_result("Reject incompatible filter category", TRANSACTION_RESULT_INVALID_FILTER,
                  transaction_filter(&data, &filter, matched_ids, 4U, &matched_count));

    expect_bool("Parse valid leap-day date", 1, date_parse("2028-02-29", &parsed_date));
    expect_bool("Reject non-leap-year February 29", 0, date_parse("2027-02-29", &parsed_date));
    expect_bool("Reject April 31", 0, date_parse("2026-04-31", &parsed_date));
    expect_bool("Parse valid month", 1, month_parse("2026-11", &parsed_date.year, &parsed_date.month));
    expect_bool("Reject month 13", 0, month_parse("2026-13", &parsed_date.year, &parsed_date.month));
    expect_bool("Parse amount with two decimals", 1, amount_parse_cents("25.50", &parsed_cents));
    expect_int("Parsed amount uses cents", 2550LL, parsed_cents);
    expect_bool("Parse amount with one decimal", 1, amount_parse_cents("12.5", &parsed_cents));
    expect_int("One decimal is converted to cents", 1250LL, parsed_cents);
    expect_bool("Reject amount with three decimals", 0, amount_parse_cents("1.234", &parsed_cents));
    expect_bool("Reject negative amount text", 0, amount_parse_cents("-1.00", &parsed_cents));
    expect_bool("Reject zero amount text", 0, amount_parse_cents("0.00", &parsed_cents));
    expect_bool("Reject overflowing amount text", 0,
                amount_parse_cents("999999999999999999999999.99", &parsed_cents));
    expect_bool("Accept maximum representable cents", 1,
                amount_parse_cents("92233720368547758.07", &parsed_cents));
    expect_int("Maximum amount equals LLONG_MAX", LLONG_MAX, parsed_cents);

    transaction_data_init(&data);
    for (index = 0U; index < MAX_TRANSACTIONS; ++index) {
        result = transaction_add(&data, TRANSACTION_EXPENSE, 100LL,
                                 CATEGORY_FOOD, (Date){2026, 11, 23}, "capacity", NULL);
        if (result != TRANSACTION_RESULT_OK) {
            break;
        }
    }
    expect_int("Fill transaction array to maximum", (long long)MAX_TRANSACTIONS,
               (long long)data.transaction_count);
    expect_result("Reject transaction beyond capacity", TRANSACTION_RESULT_CAPACITY_REACHED,
                  transaction_add(&data, TRANSACTION_EXPENSE, 100LL,
                                  CATEGORY_FOOD, (Date){2026, 11, 23}, "overflow", NULL));

    puts("------------------------------------------------------------------------------------------------");
    (void)printf("Tests run: %d | Passed: %d | Failed: %d\n",
                 tests_run, tests_run - tests_failed, tests_failed);
    return (tests_failed == 0) ? 0 : 1;
}
