#ifndef STORAGE_H
#define STORAGE_H

#include <stdbool.h>

#include "app_types.h"

typedef enum {
    STORAGE_RESULT_OK = 0,
    STORAGE_RESULT_INVALID_ARGUMENT,
    STORAGE_RESULT_IO_ERROR,
    STORAGE_RESULT_INVALID_FORMAT,
    STORAGE_RESULT_INVALID_DATA
} StorageResult;

#define TRANSACTIONS_FILE "transactions.txt"
#define BUDGETS_FILE "budgets.txt"

StorageResult storage_load(AppData *data,
                           const char *transactions_path,
                           const char *budgets_path);
StorageResult storage_save(const AppData *data,
                           const char *transactions_path,
                           const char *budgets_path);
const char *storage_result_message(StorageResult result);

#endif
