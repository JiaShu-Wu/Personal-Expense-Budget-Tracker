#include "storage.h"

#include "budget.h"
#include "transaction.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STORAGE_LINE_CAPACITY 512U
#define STORAGE_PATH_CAPACITY 512U
#define TRANSACTION_HEADER "PETR_TRANSACTIONS_V1"
#define BUDGET_HEADER "PETR_BUDGETS_V1"

static void strip_line_ending(char *line)
{
    size_t length = strlen(line);
    while (length > 0U && (line[length - 1U] == '\n' || line[length - 1U] == '\r')) {
        line[--length] = '\0';
    }
}

static bool parse_long_long(const char *text, long long *value)
{
    char *end = NULL;
    long long parsed;

    if (text == NULL || value == NULL || text[0] == '\0') {
        return false;
    }
    errno = 0;
    parsed = strtoll(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0') {
        return false;
    }
    *value = parsed;
    return true;
}

static bool parse_int(const char *text, int *value)
{
    long long parsed;
    if (!parse_long_long(text, &parsed) || parsed < INT_MIN || parsed > INT_MAX) {
        return false;
    }
    *value = (int)parsed;
    return true;
}

static bool split_fields(char *line, char *fields[], size_t field_count)
{
    size_t index;
    char *cursor = line;

    for (index = 0U; index + 1U < field_count; ++index) {
        char *separator = strchr(cursor, '|');
        if (separator == NULL) {
            return false;
        }
        *separator = '\0';
        fields[index] = cursor;
        cursor = separator + 1;
    }
    if (strchr(cursor, '|') != NULL) {
        return false;
    }
    fields[field_count - 1U] = cursor;
    return true;
}

static int hex_value(char character)
{
    if (character >= '0' && character <= '9') return character - '0';
    if (character >= 'A' && character <= 'F') return character - 'A' + 10;
    if (character >= 'a' && character <= 'f') return character - 'a' + 10;
    return -1;
}

static bool decode_description(const char *encoded, char *decoded, size_t capacity)
{
    size_t output = 0U;
    size_t index = 0U;

    if (encoded == NULL || decoded == NULL || capacity == 0U) {
        return false;
    }
    while (encoded[index] != '\0') {
        unsigned char value;
        if (encoded[index] == '%') {
            int high;
            int low;
            if (encoded[index + 1U] == '\0' || encoded[index + 2U] == '\0') {
                return false;
            }
            high = hex_value(encoded[index + 1U]);
            low = hex_value(encoded[index + 2U]);
            if (high < 0 || low < 0) {
                return false;
            }
            value = (unsigned char)((high << 4) | low);
            index += 3U;
        } else {
            value = (unsigned char)encoded[index++];
            if (value == '|' || value == '\n' || value == '\r') {
                return false;
            }
        }
        if (value == '\0' || output + 1U >= capacity) {
            return false;
        }
        decoded[output++] = (char)value;
    }
    decoded[output] = '\0';
    return true;
}

static bool encode_description(const char *description, char *encoded,
                               size_t capacity)
{
    static const char hex[] = "0123456789ABCDEF";
    size_t input;
    size_t output = 0U;

    if (description == NULL || encoded == NULL || capacity == 0U) {
        return false;
    }
    for (input = 0U; description[input] != '\0'; ++input) {
        unsigned char value = (unsigned char)description[input];
        bool must_escape = value == '%' || value == '|' || value == '\n' ||
                           value == '\r' || value == '\t' || value < 32U ||
                           value > 126U;
        if (must_escape) {
            if (output + 3U >= capacity) return false;
            encoded[output++] = '%';
            encoded[output++] = hex[value >> 4];
            encoded[output++] = hex[value & 0x0FU];
        } else {
            if (output + 1U >= capacity) return false;
            encoded[output++] = (char)value;
        }
    }
    encoded[output] = '\0';
    return true;
}

static StorageResult load_transactions(AppData *data, const char *path)
{
    FILE *file = fopen(path, "r");
    char line[STORAGE_LINE_CAPACITY];
    int maximum_id = 0;

    if (file == NULL) {
        return (errno == ENOENT) ? STORAGE_RESULT_OK : STORAGE_RESULT_IO_ERROR;
    }
    if (fgets(line, sizeof(line), file) == NULL) {
        (void)fclose(file);
        return STORAGE_RESULT_INVALID_FORMAT;
    }
    strip_line_ending(line);
    if (strcmp(line, TRANSACTION_HEADER) != 0) {
        (void)fclose(file);
        return STORAGE_RESULT_INVALID_FORMAT;
    }

    while (fgets(line, sizeof(line), file) != NULL) {
        char *fields[8];
        int id;
        int type_value;
        int category_value;
        int year;
        int month;
        int day;
        long long amount;
        char description[DESCRIPTION_CAPACITY];
        size_t index;
        int generated_id = 0;
        TransactionResult transaction_result;

        if (strchr(line, '\n') == NULL && !feof(file)) {
            (void)fclose(file);
            return STORAGE_RESULT_INVALID_FORMAT;
        }
        strip_line_ending(line);
        if (line[0] == '\0' ||
            !split_fields(line, fields, sizeof(fields) / sizeof(fields[0])) ||
            !parse_int(fields[0], &id) || id <= 0 || id == INT_MAX ||
            !parse_int(fields[1], &type_value) ||
            !parse_long_long(fields[2], &amount) ||
            !parse_int(fields[3], &category_value) ||
            !parse_int(fields[4], &year) ||
            !parse_int(fields[5], &month) ||
            !parse_int(fields[6], &day) ||
            !decode_description(fields[7], description, sizeof(description))) {
            (void)fclose(file);
            return STORAGE_RESULT_INVALID_DATA;
        }

        for (index = 0U; index < data->transaction_count; ++index) {
            if (data->transactions[index].id == id) {
                (void)fclose(file);
                return STORAGE_RESULT_INVALID_DATA;
            }
        }

        transaction_result = transaction_add(
            data, (TransactionType)type_value, amount, (Category)category_value,
            (Date){year, month, day}, description, &generated_id);
        if (transaction_result != TRANSACTION_RESULT_OK) {
            (void)fclose(file);
            return STORAGE_RESULT_INVALID_DATA;
        }
        data->transactions[data->transaction_count - 1U].id = id;
        if (id > maximum_id) maximum_id = id;
    }

    if (ferror(file) != 0) {
        (void)fclose(file);
        return STORAGE_RESULT_IO_ERROR;
    }
    if (fclose(file) != 0) {
        return STORAGE_RESULT_IO_ERROR;
    }
    data->next_transaction_id = maximum_id + 1;
    return STORAGE_RESULT_OK;
}

static StorageResult load_budgets(AppData *data, const char *path)
{
    FILE *file = fopen(path, "r");
    char line[STORAGE_LINE_CAPACITY];

    if (file == NULL) {
        return (errno == ENOENT) ? STORAGE_RESULT_OK : STORAGE_RESULT_IO_ERROR;
    }
    if (fgets(line, sizeof(line), file) == NULL) {
        (void)fclose(file);
        return STORAGE_RESULT_INVALID_FORMAT;
    }
    strip_line_ending(line);
    if (strcmp(line, BUDGET_HEADER) != 0) {
        (void)fclose(file);
        return STORAGE_RESULT_INVALID_FORMAT;
    }

    while (fgets(line, sizeof(line), file) != NULL) {
        char *fields[3];
        int year;
        int month;
        long long amount;
        Budget existing;
        BudgetResult result;

        if (strchr(line, '\n') == NULL && !feof(file)) {
            (void)fclose(file);
            return STORAGE_RESULT_INVALID_FORMAT;
        }
        strip_line_ending(line);
        if (line[0] == '\0' ||
            !split_fields(line, fields, sizeof(fields) / sizeof(fields[0])) ||
            !parse_int(fields[0], &year) || !parse_int(fields[1], &month) ||
            !parse_long_long(fields[2], &amount)) {
            (void)fclose(file);
            return STORAGE_RESULT_INVALID_DATA;
        }
        if (budget_get(data, year, month, &existing) == BUDGET_RESULT_OK) {
            (void)fclose(file);
            return STORAGE_RESULT_INVALID_DATA;
        }
        result = budget_set(data, year, month, amount);
        if (result != BUDGET_RESULT_OK) {
            (void)fclose(file);
            return STORAGE_RESULT_INVALID_DATA;
        }
    }

    if (ferror(file) != 0) {
        (void)fclose(file);
        return STORAGE_RESULT_IO_ERROR;
    }
    return (fclose(file) == 0) ? STORAGE_RESULT_OK : STORAGE_RESULT_IO_ERROR;
}

StorageResult storage_load(AppData *data,
                           const char *transactions_path,
                           const char *budgets_path)
{
    AppData loaded;
    StorageResult result;

    if (data == NULL || transactions_path == NULL || budgets_path == NULL) {
        return STORAGE_RESULT_INVALID_ARGUMENT;
    }
    transaction_data_init(&loaded);
    result = load_transactions(&loaded, transactions_path);
    if (result != STORAGE_RESULT_OK) return result;
    result = load_budgets(&loaded, budgets_path);
    if (result != STORAGE_RESULT_OK) return result;
    *data = loaded;
    return STORAGE_RESULT_OK;
}

static bool make_temp_path(const char *path, char *temporary, size_t capacity)
{
    int written = snprintf(temporary, capacity, "%s.tmp", path);
    return written >= 0 && (size_t)written < capacity;
}

static StorageResult save_transactions(const AppData *data, const char *path)
{
    char temporary[STORAGE_PATH_CAPACITY];
    FILE *file;
    size_t index;

    if (!make_temp_path(path, temporary, sizeof(temporary))) {
        return STORAGE_RESULT_INVALID_ARGUMENT;
    }
    file = fopen(temporary, "w");
    if (file == NULL) return STORAGE_RESULT_IO_ERROR;
    if (fprintf(file, "%s\n", TRANSACTION_HEADER) < 0) {
        (void)fclose(file);
        (void)remove(temporary);
        return STORAGE_RESULT_IO_ERROR;
    }

    for (index = 0U; index < data->transaction_count; ++index) {
        const Transaction *record = &data->transactions[index];
        char encoded[DESCRIPTION_CAPACITY * 3U];
        if (!encode_description(record->description, encoded, sizeof(encoded)) ||
            fprintf(file, "%d|%d|%lld|%d|%d|%d|%d|%s\n",
                    record->id, (int)record->type, record->amount_cents,
                    (int)record->category, record->date.year, record->date.month,
                    record->date.day, encoded) < 0) {
            (void)fclose(file);
            (void)remove(temporary);
            return STORAGE_RESULT_IO_ERROR;
        }
    }

    if (fclose(file) != 0) {
        (void)remove(temporary);
        return STORAGE_RESULT_IO_ERROR;
    }
    if (rename(temporary, path) != 0) {
        (void)remove(temporary);
        return STORAGE_RESULT_IO_ERROR;
    }
    return STORAGE_RESULT_OK;
}

static StorageResult save_budgets(const AppData *data, const char *path)
{
    char temporary[STORAGE_PATH_CAPACITY];
    FILE *file;
    size_t index;

    if (!make_temp_path(path, temporary, sizeof(temporary))) {
        return STORAGE_RESULT_INVALID_ARGUMENT;
    }
    file = fopen(temporary, "w");
    if (file == NULL) return STORAGE_RESULT_IO_ERROR;
    if (fprintf(file, "%s\n", BUDGET_HEADER) < 0) {
        (void)fclose(file);
        (void)remove(temporary);
        return STORAGE_RESULT_IO_ERROR;
    }
    for (index = 0U; index < data->budget_count; ++index) {
        const Budget *budget = &data->budgets[index];
        if (fprintf(file, "%d|%d|%lld\n", budget->year, budget->month,
                    budget->amount_cents) < 0) {
            (void)fclose(file);
            (void)remove(temporary);
            return STORAGE_RESULT_IO_ERROR;
        }
    }
    if (fclose(file) != 0) {
        (void)remove(temporary);
        return STORAGE_RESULT_IO_ERROR;
    }
    if (rename(temporary, path) != 0) {
        (void)remove(temporary);
        return STORAGE_RESULT_IO_ERROR;
    }
    return STORAGE_RESULT_OK;
}

StorageResult storage_save(const AppData *data,
                           const char *transactions_path,
                           const char *budgets_path)
{
    StorageResult result;

    if (data == NULL || transactions_path == NULL || budgets_path == NULL ||
        data->transaction_count > MAX_TRANSACTIONS ||
        data->budget_count > MAX_BUDGETS) {
        return STORAGE_RESULT_INVALID_ARGUMENT;
    }
    result = save_transactions(data, transactions_path);
    if (result != STORAGE_RESULT_OK) return result;
    return save_budgets(data, budgets_path);
}

const char *storage_result_message(StorageResult result)
{
    switch (result) {
        case STORAGE_RESULT_OK: return "Success";
        case STORAGE_RESULT_INVALID_ARGUMENT: return "Invalid argument";
        case STORAGE_RESULT_IO_ERROR: return "File input/output error";
        case STORAGE_RESULT_INVALID_FORMAT: return "Unrecognised data-file format";
        case STORAGE_RESULT_INVALID_DATA: return "Data file contains invalid records";
        default: return "Unknown storage error";
    }
}
