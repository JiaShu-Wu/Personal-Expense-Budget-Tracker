#include "ui.h"
#include "app.h"
#include "transaction.h"
#include "validation.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    LINE_READ_OK,
    LINE_READ_EOF,
    LINE_READ_TOO_LONG
} LineReadStatus;

static LineReadStatus read_line(char *buffer, size_t capacity)
{
    size_t length;

    if (buffer == NULL || capacity < 2U) {
        return LINE_READ_TOO_LONG;
    }

    if (fgets(buffer, (int)capacity, stdin) == NULL) {
        return LINE_READ_EOF;
    }

    length = strlen(buffer);
    if (length > 0U && buffer[length - 1U] == '\n') {
        buffer[length - 1U] = '\0';
        return LINE_READ_OK;
    }

    if (feof(stdin)) {
        return LINE_READ_OK;
    }

    {
        int character;
        do {
            character = getchar();
        } while (character != '\n' && character != EOF);
    }
    return LINE_READ_TOO_LONG;
}

static bool parse_integer(const char *text, int *value)
{
    char *end = NULL;
    long parsed;

    if (text == NULL || value == NULL) {
        return false;
    }

    errno = 0;
    parsed = strtol(text, &end, 10);
    if (text == end || errno == ERANGE || parsed < INT_MIN || parsed > INT_MAX) {
        return false;
    }
    while (*end != '\0' && isspace((unsigned char)*end)) {
        ++end;
    }
    if (*end != '\0') {
        return false;
    }
    *value = (int)parsed;
    return true;
}

static bool read_prompt_line(const char *prompt, char *buffer, size_t capacity,
                             bool allow_empty)
{
    LineReadStatus status;

    for (;;) {
        (void)printf("%s", prompt);
        (void)fflush(stdout);
        status = read_line(buffer, capacity);
        if (status == LINE_READ_EOF) {
            return false;
        }
        if (status == LINE_READ_TOO_LONG) {
            puts("Input is too long. Please try again.");
            continue;
        }
        if (!allow_empty && buffer[0] == '\0') {
            puts("Input cannot be empty.");
            continue;
        }
        return true;
    }
}

static bool read_integer_prompt(const char *prompt, int minimum, int maximum,
                                int *value)
{
    char buffer[64];
    int parsed;

    for (;;) {
        if (!read_prompt_line(prompt, buffer, sizeof(buffer), false)) {
            return false;
        }
        if (parse_integer(buffer, &parsed) && parsed >= minimum && parsed <= maximum) {
            *value = parsed;
            return true;
        }
        (void)printf("Please enter a whole number from %d to %d.\n", minimum, maximum);
    }
}

static bool read_amount_prompt(long long *amount_cents)
{
    char buffer[64];

    for (;;) {
        if (!read_prompt_line("Amount (e.g. 25.50): ", buffer, sizeof(buffer), false)) {
            return false;
        }
        if (amount_parse_cents(buffer, amount_cents)) {
            return true;
        }
        puts("Invalid amount. Enter a positive amount with at most two decimal places.");
    }
}

static bool read_date_prompt(Date *date)
{
    char buffer[32];

    for (;;) {
        if (!read_prompt_line("Date (YYYY-MM-DD): ", buffer, sizeof(buffer), false)) {
            return false;
        }
        if (date_parse(buffer, date)) {
            return true;
        }
        puts("Invalid date. Use a real calendar date in YYYY-MM-DD format.");
    }
}

static bool read_month_prompt(int *year, int *month)
{
    char buffer[32];

    for (;;) {
        if (!read_prompt_line("Month (YYYY-MM): ", buffer, sizeof(buffer), false)) {
            return false;
        }
        if (month_parse(buffer, year, month)) {
            return true;
        }
        puts("Invalid month. Use YYYY-MM, with a month from 01 to 12.");
    }
}

static bool read_transaction_type(TransactionType *type)
{
    int choice;

    puts("Transaction type: 1. Income  2. Expense");
    if (!read_integer_prompt("Choose type: ", 1, 2, &choice)) {
        return false;
    }
    *type = (choice == 1) ? TRANSACTION_INCOME : TRANSACTION_EXPENSE;
    return true;
}

static void print_category_options(TransactionType type)
{
    if (type == TRANSACTION_INCOME) {
        puts("1. Salary  2. Allowance  3. Scholarship  4. Gift  5. Other income");
    } else {
        puts("1. Food  2. Transport  3. Shopping  4. Bills");
        puts("5. Education  6. Healthcare  7. Entertainment  8. Other expense");
    }
}

static bool read_category_for_type(TransactionType type, Category *category)
{
    int choice;
    int maximum = (type == TRANSACTION_INCOME) ? 5 : 8;

    print_category_options(type);
    if (!read_integer_prompt("Choose category: ", 1, maximum, &choice)) {
        return false;
    }

    if (type == TRANSACTION_INCOME) {
        *category = (Category)(CATEGORY_SALARY + choice - 1);
    } else {
        *category = (Category)(CATEGORY_FOOD + choice - 1);
    }
    return true;
}

static bool read_any_category(Category *category)
{
    int choice;

    puts("1. Salary  2. Allowance  3. Scholarship  4. Gift  5. Other income");
    puts("6. Food  7. Transport  8. Shopping  9. Bills  10. Education");
    puts("11. Healthcare  12. Entertainment  13. Other expense  0. No category filter");
    if (!read_integer_prompt("Choose category: ", 0, 13, &choice)) {
        return false;
    }
    if (choice == 0) {
        return true;
    }
    *category = (Category)choice;
    return true;
}

static bool read_transaction_details(TransactionType *type,
                                     long long *amount_cents,
                                     Category *category,
                                     Date *date,
                                     char *description,
                                     size_t description_capacity)
{
    if (!read_transaction_type(type) ||
        !read_amount_prompt(amount_cents) ||
        !read_category_for_type(*type, category) ||
        !read_date_prompt(date) ||
        !read_prompt_line("Description (optional): ", description,
                          description_capacity, true)) {
        return false;
    }
    return true;
}

static void print_amount(long long amount_cents)
{
    (void)printf("%lld.%02lld", amount_cents / 100LL, amount_cents % 100LL);
}

static void print_transaction(const Transaction *transaction)
{
    (void)printf("%-5d %-8s S$", transaction->id,
                 transaction_type_name(transaction->type));
    print_amount(transaction->amount_cents);
    (void)printf(" %-16s %04d-%02d-%02d  %s\n",
                 transaction_category_name(transaction->category),
                 transaction->date.year, transaction->date.month,
                 transaction->date.day, transaction->description);
}

static void print_transaction_header(void)
{
    puts("ID    TYPE     AMOUNT       CATEGORY          DATE        DESCRIPTION");
    puts("--------------------------------------------------------------------------");
}

static void print_result(TransactionResult result)
{
    if (result == TRANSACTION_RESULT_OK) {
        puts("Operation completed successfully.");
    } else {
        (void)printf("Operation failed: %s.\n", transaction_result_message(result));
    }
}

void ui_print_welcome(void)
{
    puts("\n===============================================");
    puts("       PERSONAL EXPENSE & BUDGET TRACKER");
    puts("===============================================");
}

void ui_print_main_menu(void)
{
    puts("\n--------------- MAIN MENU --------------------");
    puts("1. Add Transaction");
    puts("2. View Transactions");
    puts("3. Edit Transaction");
    puts("4. Delete Transaction");
    puts("5. Search / Filter Transactions");
    puts("6. Monthly Financial Report (DD3)");
    puts("7. Set Monthly Budget (DD3)");
    puts("8. Budget Health Dashboard (DD3)");
    puts("9. Exit");
    puts("-----------------------------------------------");
    printf("Enter your choice: ");
    (void)fflush(stdout);
}

void ui_print_invalid_menu_choice(void)
{
    puts("Invalid menu choice. Please enter a number from 1 to 9.");
}

void ui_print_feature_placeholder(AppState state)
{
    printf("\n[%s]\n", app_state_name(state));
    puts("This feature is scheduled for a later development stage.");
    puts("The FSM navigation for this application mode is working.");
}

void ui_print_goodbye(void)
{
    puts("\nApplication closed. Thank you for using the tracker.");
}

bool ui_read_menu_choice(int *choice)
{
    char buffer[64];
    LineReadStatus status;

    if (choice == NULL) {
        return false;
    }
    status = read_line(buffer, sizeof(buffer));
    if (status == LINE_READ_EOF) {
        return false;
    }
    if (status == LINE_READ_TOO_LONG || !parse_integer(buffer, choice)) {
        *choice = -1;
    }
    return true;
}

bool ui_handle_add_transaction(AppData *data)
{
    TransactionType type;
    long long amount_cents;
    Category category;
    Date date;
    char description[DESCRIPTION_CAPACITY];
    int created_id = 0;
    TransactionResult result;

    puts("\n--- ADD TRANSACTION ---");
    if (!read_transaction_details(&type, &amount_cents, &category, &date,
                                  description, sizeof(description))) {
        return false;
    }

    result = transaction_add(data, type, amount_cents, category, date,
                             description, &created_id);
    print_result(result);
    if (result == TRANSACTION_RESULT_OK) {
        (void)printf("Created transaction ID: %d\n", created_id);
    }
    return ui_wait_for_enter();
}

bool ui_handle_view_transactions(const AppData *data)
{
    size_t index;

    puts("\n--- ALL TRANSACTIONS ---");
    if (data == NULL || data->transaction_count == 0U) {
        puts("No transactions have been recorded yet.");
    } else {
        print_transaction_header();
        for (index = 0U; index < data->transaction_count; ++index) {
            print_transaction(&data->transactions[index]);
        }
        (void)printf("\nTotal records: %zu\n", data->transaction_count);
    }
    return ui_wait_for_enter();
}

bool ui_handle_edit_transaction(AppData *data)
{
    int id;
    Transaction existing;
    TransactionResult result;
    TransactionType type;
    long long amount_cents;
    Category category;
    Date date;
    char description[DESCRIPTION_CAPACITY];

    puts("\n--- EDIT TRANSACTION ---");
    if (!read_integer_prompt("Transaction ID: ", 1, INT_MAX, &id)) {
        return false;
    }
    result = transaction_get(data, id, &existing);
    if (result != TRANSACTION_RESULT_OK) {
        print_result(result);
        return ui_wait_for_enter();
    }

    puts("Current transaction:");
    print_transaction(&existing);
    puts("Enter the replacement transaction details:");
    if (!read_transaction_details(&type, &amount_cents, &category, &date,
                                  description, sizeof(description))) {
        return false;
    }

    result = transaction_update(data, id, type, amount_cents, category,
                                 date, description);
    print_result(result);
    return ui_wait_for_enter();
}

bool ui_handle_delete_transaction(AppData *data)
{
    int id;
    Transaction existing;
    TransactionResult result;
    bool confirmed;

    puts("\n--- DELETE TRANSACTION ---");
    if (!read_integer_prompt("Transaction ID: ", 1, INT_MAX, &id)) {
        return false;
    }
    result = transaction_get(data, id, &existing);
    if (result != TRANSACTION_RESULT_OK) {
        print_result(result);
        return ui_wait_for_enter();
    }

    print_transaction(&existing);
    if (!ui_confirm_yes_no("Delete this transaction? (y/n): ", &confirmed)) {
        return false;
    }
    if (!confirmed) {
        puts("Deletion cancelled.");
        return ui_wait_for_enter();
    }

    print_result(transaction_delete(data, id));
    return ui_wait_for_enter();
}

bool ui_handle_filter_transactions(const AppData *data)
{
    TransactionFilter filter = {0};
    int type_choice;
    int category_choice;
    int matched_ids[MAX_TRANSACTIONS];
    size_t matched_count = 0U;
    size_t index;
    Transaction transaction;
    TransactionResult result;

    puts("\n--- SEARCH / FILTER TRANSACTIONS ---");
    filter.use_month = true;
    if (!read_month_prompt(&filter.year, &filter.month)) {
        return false;
    }

    puts("Transaction type: 0. All  1. Income  2. Expense");
    if (!read_integer_prompt("Choose type: ", 0, 2, &type_choice)) {
        return false;
    }
    if (type_choice != 0) {
        filter.use_type = true;
        filter.type = (type_choice == 1) ? TRANSACTION_INCOME : TRANSACTION_EXPENSE;
    }

    puts("Apply a category filter? 1. Yes  0. No");
    if (!read_integer_prompt("Choose: ", 0, 1, &category_choice)) {
        return false;
    }
    if (category_choice == 1) {
        if (filter.use_type) {
            if (!read_category_for_type(filter.type, &filter.category)) {
                return false;
            }
        } else {
            if (!read_any_category(&filter.category)) {
                return false;
            }
            if (filter.category != 0) {
                filter.use_category = true;
            }
        }
        if (filter.use_type) {
            filter.use_category = true;
        }
    }

    result = transaction_filter(data, &filter, matched_ids,
                                MAX_TRANSACTIONS, &matched_count);
    if (result != TRANSACTION_RESULT_OK) {
        print_result(result);
        return ui_wait_for_enter();
    }

    if (matched_count == 0U) {
        puts("No matching transactions were found.");
    } else {
        print_transaction_header();
        for (index = 0U; index < matched_count; ++index) {
            if (transaction_get(data, matched_ids[index], &transaction) ==
                TRANSACTION_RESULT_OK) {
                print_transaction(&transaction);
            }
        }
        (void)printf("\nMatching records: %zu\n", matched_count);
    }
    return ui_wait_for_enter();
}

bool ui_confirm_yes_no(const char *prompt, bool *confirmed)
{
    char buffer[32];
    LineReadStatus status;
    char *cursor;
    int answer;

    if (prompt == NULL || confirmed == NULL) {
        return false;
    }
    for (;;) {
        (void)printf("%s", prompt);
        (void)fflush(stdout);
        status = read_line(buffer, sizeof(buffer));
        if (status == LINE_READ_EOF) {
            return false;
        }
        if (status == LINE_READ_TOO_LONG) {
            puts("Please enter y or n.");
            continue;
        }

        cursor = buffer;
        while (*cursor != '\0' && isspace((unsigned char)*cursor)) {
            ++cursor;
        }
        answer = (*cursor == '\0') ? 0 : toupper((unsigned char)*cursor);
        if (answer == 'Y' || answer == 'N') {
            ++cursor;
            while (*cursor != '\0' && isspace((unsigned char)*cursor)) {
                ++cursor;
            }
            if (*cursor == '\0') {
                *confirmed = (answer == 'Y');
                return true;
            }
        }
        puts("Invalid response. Please enter y or n.");
    }
}

bool ui_confirm_exit(bool *confirmed)
{
    return ui_confirm_yes_no("Are you sure you want to exit? (y/n): ", confirmed);
}

bool ui_wait_for_enter(void)
{
    char buffer[8];
    puts("\nPress Enter to return to the main menu...");
    return read_line(buffer, sizeof(buffer)) != LINE_READ_EOF;
}
