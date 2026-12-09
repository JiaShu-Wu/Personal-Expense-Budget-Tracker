#ifndef VALIDATION_H
#define VALIDATION_H

#include <stdbool.h>

#include "app_types.h"

/* Validate calendar dates, including leap years. */
bool date_is_valid(Date date);

/* Parse strict YYYY-MM-DD and YYYY-MM input formats. */
bool date_parse(const char *text, Date *date);
bool month_parse(const char *text, int *year, int *month);

/* Parse a positive monetary amount with at most two decimal places. */
bool amount_parse_cents(const char *text, long long *amount_cents);

#endif
