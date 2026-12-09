#include "transaction.h"

#include "validation.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

static size_t find_transaction_index(const AppData *data, int id)
{
    size_t index;

    for (index = 0U; index < data->transaction_count; ++index) {
        if (data->transactions[index].id == id) {
            return index;
        }
    }
    return data->transaction_count;
}

static TransactionResult validate_transaction_fields(TransactionType type,
                                                      long long amount_cents,
                                                      Category category,
                                                      Date date,
                                                      const char *description)
{
    if (type != TRANSACTION_INCOME && type != TRANSACTION_EXPENSE) {
        return TRANSACTION_RESULT_INVALID_ARGUMENT;
    }
    if (amount_cents <= 0LL) {
        return TRANSACTION_RESULT_INVALID_AMOUNT;
    }
    if (!transaction_category_is_valid(type, category)) {
        return TRANSACTION_RESULT_INVALID_CATEGORY;
    }
    if (!date_is_valid(date)) {
        return TRANSACTION_RESULT_INVALID_DATE;
    }
    if (description != NULL && strlen(description) >= DESCRIPTION_CAPACITY) {
        return TRANSACTION_RESULT_DESCRIPTION_TOO_LONG;
    }
    return TRANSACTION_RESULT_OK;
}

void transaction_data_init(AppData *data)
{
    if (data != NULL) {
        memset(data, 0, sizeof(*data));
        data->next_transaction_id = 1;
    }
}

bool transaction_category_is_valid(TransactionType type, Category category)
{
    if (type == TRANSACTION_INCOME) {
        return category >= CATEGORY_SALARY && category <= CATEGORY_INCOME_OTHER;
    }
    if (type == TRANSACTION_EXPENSE) {
        return category >= CATEGORY_FOOD && category <= CATEGORY_EXPENSE_OTHER;
    }
    return false;
}

const char *transaction_type_name(TransactionType type)
{
    switch (type) {
        case TRANSACTION_INCOME: return "Income";
        case TRANSACTION_EXPENSE: return "Expense";
        default: return "Unknown";
    }
}

const char *transaction_category_name(Category category)
{
    switch (category) {
        case CATEGORY_SALARY: return "Salary";
        case CATEGORY_ALLOWANCE: return "Allowance";
        case CATEGORY_SCHOLARSHIP: return "Scholarship";
        case CATEGORY_GIFT: return "Gift";
        case CATEGORY_INCOME_OTHER: return "Other income";
        case CATEGORY_FOOD: return "Food";
        case CATEGORY_TRANSPORT: return "Transport";
        case CATEGORY_SHOPPING: return "Shopping";
        case CATEGORY_BILLS: return "Bills";
        case CATEGORY_EDUCATION: return "Education";
        case CATEGORY_HEALTHCARE: return "Healthcare";
        case CATEGORY_ENTERTAINMENT: return "Entertainment";
        case CATEGORY_EXPENSE_OTHER: return "Other expense";
        default: return "Unknown";
    }
}

const char *transaction_result_message(TransactionResult result)
{
    switch (result) {
        case TRANSACTION_RESULT_OK: return "Success";
        case TRANSACTION_RESULT_INVALID_ARGUMENT: return "Invalid argument";
        case TRANSACTION_RESULT_INVALID_AMOUNT: return "Amount must be greater than zero";
        case TRANSACTION_RESULT_INVALID_DATE: return "Invalid calendar date";
        case TRANSACTION_RESULT_INVALID_CATEGORY: return "Category does not match transaction type";
        case TRANSACTION_RESULT_DESCRIPTION_TOO_LONG: return "Description is too long";
        case TRANSACTION_RESULT_CAPACITY_REACHED: return "Transaction capacity reached";
        case TRANSACTION_RESULT_NOT_FOUND: return "Transaction ID not found";
        case TRANSACTION_RESULT_ID_EXHAUSTED: return "Transaction ID capacity exhausted";
        case TRANSACTION_RESULT_INVALID_FILTER: return "Invalid filter criteria";
        default: return "Unknown transaction error";
    }
}

TransactionResult transaction_add(AppData *data,
                                  TransactionType type,
                                  long long amount_cents,
                                  Category category,
                                  Date date,
                                  const char *description,
                                  int *created_id)
{
    TransactionResult result;
    Transaction *destination;

    if (data == NULL || data->transaction_count > MAX_TRANSACTIONS ||
        data->next_transaction_id <= 0) {
        return TRANSACTION_RESULT_INVALID_ARGUMENT;
    }

    result = validate_transaction_fields(type, amount_cents, category,
                                          date, description);
    if (result != TRANSACTION_RESULT_OK) {
        return result;
    }
    if (data->transaction_count >= MAX_TRANSACTIONS) {
        return TRANSACTION_RESULT_CAPACITY_REACHED;
    }
    if (data->next_transaction_id == INT_MAX) {
        return TRANSACTION_RESULT_ID_EXHAUSTED;
    }

    destination = &data->transactions[data->transaction_count];
    destination->id = data->next_transaction_id;
    destination->type = type;
    destination->amount_cents = amount_cents;
    destination->category = category;
    destination->date = date;
    if (description == NULL) {
        destination->description[0] = '\0';
    } else {
        (void)snprintf(destination->description,
                       sizeof(destination->description), "%s", description);
    }

    if (created_id != NULL) {
        *created_id = destination->id;
    }
    ++data->transaction_count;
    ++data->next_transaction_id;
    return TRANSACTION_RESULT_OK;
}

TransactionResult transaction_get(const AppData *data,
                                  int id,
                                  Transaction *transaction)
{
    size_t index;

    if (data == NULL || transaction == NULL || id <= 0 ||
        data->transaction_count > MAX_TRANSACTIONS) {
        return TRANSACTION_RESULT_INVALID_ARGUMENT;
    }

    index = find_transaction_index(data, id);
    if (index == data->transaction_count) {
        return TRANSACTION_RESULT_NOT_FOUND;
    }

    *transaction = data->transactions[index];
    return TRANSACTION_RESULT_OK;
}

TransactionResult transaction_update(AppData *data,
                                     int id,
                                     TransactionType type,
                                     long long amount_cents,
                                     Category category,
                                     Date date,
                                     const char *description)
{
    TransactionResult result;
    size_t index;
    Transaction updated;

    if (data == NULL || id <= 0 || data->transaction_count > MAX_TRANSACTIONS) {
        return TRANSACTION_RESULT_INVALID_ARGUMENT;
    }

    result = validate_transaction_fields(type, amount_cents, category,
                                          date, description);
    if (result != TRANSACTION_RESULT_OK) {
        return result;
    }

    index = find_transaction_index(data, id);
    if (index == data->transaction_count) {
        return TRANSACTION_RESULT_NOT_FOUND;
    }

    updated = data->transactions[index];
    updated.type = type;
    updated.amount_cents = amount_cents;
    updated.category = category;
    updated.date = date;
    if (description == NULL) {
        updated.description[0] = '\0';
    } else {
        (void)snprintf(updated.description, sizeof(updated.description),
                       "%s", description);
    }
    data->transactions[index] = updated;
    return TRANSACTION_RESULT_OK;
}

TransactionResult transaction_delete(AppData *data, int id)
{
    size_t index;

    if (data == NULL || id <= 0 || data->transaction_count > MAX_TRANSACTIONS) {
        return TRANSACTION_RESULT_INVALID_ARGUMENT;
    }

    index = find_transaction_index(data, id);
    if (index == data->transaction_count) {
        return TRANSACTION_RESULT_NOT_FOUND;
    }

    if (index + 1U < data->transaction_count) {
        memmove(&data->transactions[index],
                &data->transactions[index + 1U],
                (data->transaction_count - index - 1U) * sizeof(Transaction));
    }
    --data->transaction_count;
    memset(&data->transactions[data->transaction_count], 0, sizeof(Transaction));
    return TRANSACTION_RESULT_OK;
}

static bool transaction_matches_filter(const Transaction *transaction,
                                       const TransactionFilter *filter)
{
    if (filter->use_month &&
        (transaction->date.year != filter->year ||
         transaction->date.month != filter->month)) {
        return false;
    }
    if (filter->use_type && transaction->type != filter->type) {
        return false;
    }
    if (filter->use_category && transaction->category != filter->category) {
        return false;
    }
    return true;
}

TransactionResult transaction_filter(const AppData *data,
                                     const TransactionFilter *filter,
                                     int *matched_ids,
                                     size_t capacity,
                                     size_t *matched_count)
{
    size_t index;
    size_t count = 0U;

    if (data == NULL || filter == NULL || matched_count == NULL ||
        data->transaction_count > MAX_TRANSACTIONS ||
        (capacity > 0U && matched_ids == NULL)) {
        return TRANSACTION_RESULT_INVALID_ARGUMENT;
    }
    *matched_count = 0U;

    if ((filter->use_type && filter->type != TRANSACTION_INCOME &&
         filter->type != TRANSACTION_EXPENSE) ||
        (filter->use_month &&
         (filter->year < 1900 || filter->year > 9999 ||
          filter->month < 1 || filter->month > 12)) ||
        (filter->use_category &&
         !((filter->category >= CATEGORY_SALARY &&
            filter->category <= CATEGORY_INCOME_OTHER) ||
           (filter->category >= CATEGORY_FOOD &&
            filter->category <= CATEGORY_EXPENSE_OTHER))) ||
        (filter->use_category && filter->use_type &&
         !transaction_category_is_valid(filter->type, filter->category))) {
        return TRANSACTION_RESULT_INVALID_FILTER;
    }

    for (index = 0U; index < data->transaction_count; ++index) {
        if (transaction_matches_filter(&data->transactions[index], filter)) {
            if (count >= capacity) {
                return TRANSACTION_RESULT_CAPACITY_REACHED;
            }
            matched_ids[count] = data->transactions[index].id;
            ++count;
        }
    }

    *matched_count = count;
    return TRANSACTION_RESULT_OK;
}
