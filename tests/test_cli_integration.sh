#!/bin/sh
# End-to-end CLI test: invalid input recovery, reports, budgeting and persistence.
set -eu

APP_PATH=${1:-./expense_tracker}
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/pet-cli-test.XXXXXX")
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM

case "$APP_PATH" in
    /*) ;;
    *) APP_PATH="$(pwd)/$APP_PATH" ;;
esac

if [ ! -x "$APP_PATH" ]; then
    echo "FAIL: application executable not found: $APP_PATH" >&2
    exit 1
fi

# First session: exercise invalid menu/amount/date recovery, record two
# transactions, set a budget, review report/dashboard, and confirm exit.
(
    cd "$TMP_DIR"
    "$APP_PATH" <<'INPUT' > first_session.log
x
1
1
-10
1000.00
1
2026-13-01
2026-12-11
Salary payment

1
2
200.00
1
2026-12-11
Lunch

7
2026-12
150.00

6
2026-12

8
2026-12

9
n
9
y
INPUT
)

assert_contains() {
    file=$1
    expected=$2
    description=$3
    if grep -Fq "$expected" "$file"; then
        printf 'PASS: %s\n' "$description"
    else
        printf 'FAIL: %s\n' "$description" >&2
        printf '  Missing output: %s\n' "$expected" >&2
        exit 1
    fi
}

assert_contains "$TMP_DIR/first_session.log" \
    "Invalid menu choice. Please enter a number from 1 to 9." \
    "invalid menu input is rejected safely"
assert_contains "$TMP_DIR/first_session.log" \
    "Invalid amount. Enter a positive amount with at most two decimal places." \
    "invalid amount is rejected and re-prompted"
assert_contains "$TMP_DIR/first_session.log" \
    "Invalid date. Use a real calendar date in YYYY-MM-DD format." \
    "invalid calendar date is rejected and re-prompted"
assert_contains "$TMP_DIR/first_session.log" \
    'Total income:   S$1000.00' \
    "monthly report calculates income correctly"
assert_contains "$TMP_DIR/first_session.log" \
    'Total expenses: S$200.00' \
    "monthly report calculates expenses correctly"
assert_contains "$TMP_DIR/first_session.log" \
    'Net balance:    S$800.00' \
    "monthly report calculates net balance correctly"
assert_contains "$TMP_DIR/first_session.log" \
    "Usage: 133.3%" \
    "budget dashboard calculates usage percentage"
assert_contains "$TMP_DIR/first_session.log" \
    "Status: EXCEEDED" \
    "budget dashboard identifies overspending"
# Second session: verify that the records and budget survive application exit.
(
    cd "$TMP_DIR"
    "$APP_PATH" <<'INPUT' > second_session.log
2

8
2026-12

9
y
INPUT
)

assert_contains "$TMP_DIR/second_session.log" \
    "Loaded 2 transaction(s) and 1 budget(s)." \
    "saved transactions and budget load after restart"
assert_contains "$TMP_DIR/second_session.log" \
    "Lunch" \
    "saved transaction description is restored"
assert_contains "$TMP_DIR/second_session.log" \
    "Status: EXCEEDED" \
    "budget status remains correct after restart"

printf '\nCLI integration checks passed.\n'
