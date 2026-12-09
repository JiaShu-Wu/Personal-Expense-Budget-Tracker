#ifndef APP_TYPES_H
#define APP_TYPES_H

#include <stdbool.h>
#include <stddef.h>

#define MAX_TRANSACTIONS 1000U
#define DESCRIPTION_CAPACITY 81U

/* Application modes controlled by the finite state machine. */
typedef enum {
    APP_STATE_MAIN_MENU = 0,
    APP_STATE_ADD_TRANSACTION,
    APP_STATE_VIEW_TRANSACTIONS,
    APP_STATE_EDIT_TRANSACTION,
    APP_STATE_DELETE_TRANSACTION,
    APP_STATE_FILTER_TRANSACTIONS,
    APP_STATE_MONTHLY_REPORT,
    APP_STATE_SET_BUDGET,
    APP_STATE_BUDGET_DASHBOARD,
    APP_STATE_EXIT_CONFIRMATION,
    APP_STATE_EXIT
} AppState;

typedef enum {
    TRANSACTION_INCOME = 1,
    TRANSACTION_EXPENSE = 2
} TransactionType;

typedef enum {
    CATEGORY_SALARY = 1,
    CATEGORY_ALLOWANCE,
    CATEGORY_SCHOLARSHIP,
    CATEGORY_GIFT,
    CATEGORY_INCOME_OTHER,
    CATEGORY_FOOD,
    CATEGORY_TRANSPORT,
    CATEGORY_SHOPPING,
    CATEGORY_BILLS,
    CATEGORY_EDUCATION,
    CATEGORY_HEALTHCARE,
    CATEGORY_ENTERTAINMENT,
    CATEGORY_EXPENSE_OTHER
} Category;

typedef struct {
    int year;
    int month;
    int day;
} Date;

typedef struct {
    int id;
    TransactionType type;
    long long amount_cents;
    Category category;
    Date date;
    char description[DESCRIPTION_CAPACITY];
} Transaction;

typedef struct {
    Transaction transactions[MAX_TRANSACTIONS];
    size_t transaction_count;
    int next_transaction_id;
} AppData;

typedef struct {
    bool use_month;
    int year;
    int month;
    bool use_type;
    TransactionType type;
    bool use_category;
    Category category;
} TransactionFilter;

typedef struct {
    AppState current_state;
    AppData data;
} App;

typedef enum {
    TRANSACTION_RESULT_OK = 0,
    TRANSACTION_RESULT_INVALID_ARGUMENT,
    TRANSACTION_RESULT_INVALID_AMOUNT,
    TRANSACTION_RESULT_INVALID_DATE,
    TRANSACTION_RESULT_INVALID_CATEGORY,
    TRANSACTION_RESULT_DESCRIPTION_TOO_LONG,
    TRANSACTION_RESULT_CAPACITY_REACHED,
    TRANSACTION_RESULT_NOT_FOUND,
    TRANSACTION_RESULT_ID_EXHAUSTED,
    TRANSACTION_RESULT_INVALID_FILTER
} TransactionResult;

#endif
