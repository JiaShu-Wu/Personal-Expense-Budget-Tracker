#ifndef TRANSACTION_H
#define TRANSACTION_H

#include <stdbool.h>
#include <stddef.h>

#include "app_types.h"

void transaction_data_init(AppData *data);

TransactionResult transaction_add(AppData *data,
                                  TransactionType type,
                                  long long amount_cents,
                                  Category category,
                                  Date date,
                                  const char *description,
                                  int *created_id);

TransactionResult transaction_get(const AppData *data,
                                  int id,
                                  Transaction *transaction);

TransactionResult transaction_update(AppData *data,
                                     int id,
                                     TransactionType type,
                                     long long amount_cents,
                                     Category category,
                                     Date date,
                                     const char *description);

TransactionResult transaction_delete(AppData *data, int id);

TransactionResult transaction_filter(const AppData *data,
                                     const TransactionFilter *filter,
                                     int *matched_ids,
                                     size_t capacity,
                                     size_t *matched_count);

bool transaction_category_is_valid(TransactionType type, Category category);
const char *transaction_type_name(TransactionType type);
const char *transaction_category_name(Category category);
const char *transaction_result_message(TransactionResult result);

#endif
