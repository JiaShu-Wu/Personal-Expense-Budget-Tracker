#include "validation.h"

#include <limits.h>
#include <stddef.h>
#include <string.h>

static bool is_digit(char character)
{
    return character >= '0' && character <= '9';
}

static int two_digits(const char *text)
{
    return (text[0] - '0') * 10 + (text[1] - '0');
}

static int four_digits(const char *text)
{
    return (text[0] - '0') * 1000 +
           (text[1] - '0') * 100 +
           (text[2] - '0') * 10 +
           (text[3] - '0');
}

bool date_is_valid(Date date)
{
    static const int days_per_month[] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    int maximum_day;
    bool leap_year;

    if (date.year < 1900 || date.year > 9999 ||
        date.month < 1 || date.month > 12 || date.day < 1) {
        return false;
    }

    maximum_day = days_per_month[date.month - 1];
    leap_year = (date.year % 400 == 0) ||
                ((date.year % 4 == 0) && (date.year % 100 != 0));
    if (date.month == 2 && leap_year) {
        maximum_day = 29;
    }

    return date.day <= maximum_day;
}

bool date_parse(const char *text, Date *date)
{
    Date parsed;
    size_t index;

    if (text == NULL || date == NULL || strlen(text) != 10U ||
        text[4] != '-' || text[7] != '-') {
        return false;
    }

    for (index = 0U; index < 10U; ++index) {
        if (index != 4U && index != 7U && !is_digit(text[index])) {
            return false;
        }
    }

    parsed.year = four_digits(text);
    parsed.month = two_digits(text + 5);
    parsed.day = two_digits(text + 8);

    if (!date_is_valid(parsed)) {
        return false;
    }

    *date = parsed;
    return true;
}

bool month_parse(const char *text, int *year, int *month)
{
    int parsed_year;
    int parsed_month;
    size_t index;

    if (text == NULL || year == NULL || month == NULL ||
        strlen(text) != 7U || text[4] != '-') {
        return false;
    }

    for (index = 0U; index < 7U; ++index) {
        if (index != 4U && !is_digit(text[index])) {
            return false;
        }
    }

    parsed_year = four_digits(text);
    parsed_month = two_digits(text + 5);
    if (parsed_year < 1900 || parsed_year > 9999 ||
        parsed_month < 1 || parsed_month > 12) {
        return false;
    }

    *year = parsed_year;
    *month = parsed_month;
    return true;
}

bool amount_parse_cents(const char *text, long long *amount_cents)
{
    const char *cursor;
    unsigned long long whole = 0ULL;
    unsigned int fractional = 0U;
    unsigned int fractional_digits = 0U;
    const unsigned long long maximum_whole =
        (unsigned long long)LLONG_MAX / 100ULL;
    unsigned int maximum_fractional = (unsigned int)(LLONG_MAX % 100LL);

    if (text == NULL || amount_cents == NULL) {
        return false;
    }

    cursor = text;
    while (*cursor == ' ' || *cursor == '\t') {
        ++cursor;
    }

    if (!is_digit(*cursor)) {
        return false;
    }

    while (is_digit(*cursor)) {
        unsigned int digit = (unsigned int)(*cursor - '0');
        if (whole > (maximum_whole - digit) / 10ULL) {
            return false;
        }
        whole = whole * 10ULL + digit;
        ++cursor;
    }

    if (*cursor == '.') {
        ++cursor;
        while (is_digit(*cursor) && fractional_digits < 2U) {
            fractional = fractional * 10U + (unsigned int)(*cursor - '0');
            ++fractional_digits;
            ++cursor;
        }
        if (fractional_digits == 0U || is_digit(*cursor)) {
            return false;
        }
    }

    while (*cursor == ' ' || *cursor == '\t') {
        ++cursor;
    }
    if (*cursor != '\0') {
        return false;
    }

    if (fractional_digits == 1U) {
        fractional *= 10U;
    }
    if (whole == 0ULL && fractional == 0U) {
        return false;
    }
    if (whole > maximum_whole ||
        (whole == maximum_whole && fractional > maximum_fractional)) {
        return false;
    }

    *amount_cents = (long long)(whole * 100ULL + fractional);
    return true;
}
