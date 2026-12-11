# Personal Expense & Budget Tracker

**Release:** 1.0.0  
**Language:** C11  
**Interface:** Menu-driven command-line application  
**Currency display:** SGD (S$)

A C11 application for recording personal income and expenses, reviewing monthly
financial summaries, monitoring monthly budgets, and retaining records between
sessions.

## Features

- Enum-based finite state machine (FSM) with a persistent main loop and exit confirmation.
- Add, view, edit, delete and filter income/expense transactions.
- Predefined income and expense categories with type/category validation.
- Date and monetary input validation, including leap-year checks.
- Monthly income, expense, net-balance and category-spending reports.
- One overall spending budget per calendar month.
- Budget health classification: HEALTHY (<80%), WARNING (80% to <100%), EXCEEDED (>=100%).
- ASCII budget progress bar, remaining-budget value and overspending alert.
- Automatic loading at startup and saving after completed application operations.
- Versioned local text files with encoded descriptions and temporary-file replacement.
- Independent automated tests plus a scripted command-line integration test.

## Requirements

- GCC or another C11-compatible compiler
- GNU Make
- POSIX-compatible shell for the CLI integration test (`sh`)

## Build and run

From the project root:

```sh
make
./expense_tracker
```

Or run `make run` to build and start the application.

## Test and release checks

Run all checks, including clean build, five independent C test programs and the
scripted CLI integration test:

```sh
make check
```

Run tests without cleaning first:

```sh
make test
```

Run an individual C test suite:

```sh
make test-fsm
make test-transactions
make test-reports
make test-budget
make test-storage
```

Run only the scripted CLI integration test:

```sh
make test-cli
```

The C test programs call non-interactive application functions directly; they do
not launch the interactive menu. The CLI integration script separately checks
input recovery, report output, budget status and data restoration after restart.

## Data storage

The application uses the current working directory and creates:

- `transactions.txt` — transaction records
- `budgets.txt` — monthly budget records

If the files do not exist, the application starts with empty data. Both files
have version headers. Descriptions are percent-encoded where required so that
reserved characters do not break the delimited record format. Save operations
write temporary files and rename them into place.

The two data files are saved separately, not as one cross-file transaction.
Keep a backup of both files before moving or replacing an installation. The
files contain personal financial data and are excluded by `.gitignore`; do not
commit real personal records to a public repository.

## Source layout

- `main.c`, `app.c`, `app_state.c` — entry point, FSM loop and state helpers
- `ui.c`, `ui.h` — interactive prompts and terminal output
- `transaction.c`, `transaction.h` — transaction operations
- `report.c`, `report.h` — monthly summaries and category totals
- `budget.c`, `budget.h` — monthly budgets and budget-health calculations
- `storage.c`, `storage.h` — versioned local-file loading and saving
- `validation.c`, `validation.h` — date and monetary input validation
- `app_types.h` — shared enums, structures and result types
- `tests/` — independent unit tests and CLI integration script
- `Makefile` — application, test and release-check build rules
- `VERSION` — release version identifier

## Known limitations

- Only one currency is supported; no foreign-exchange conversion is provided.
- Categories are predefined and cannot be edited by users.
- The application supports one overall monthly budget, not separate budgets per category.
- Data is stored locally in the current working directory; there is no cloud backup.
- Transactions and monthly budgets are each limited to 1,000 records.
- Transaction and budget files are saved separately. A filesystem failure between
  the two save operations may leave one file newer than the other.
- The application does not encrypt local financial data. Users should protect
  their device and keep secure backups.

## Release verification

The supplied DD4 evidence records the final clean build, automated tests,
sanitizer run and scripted CLI checks. Reproduce the checks locally with
`make check`. Actual results may vary by compiler and operating system; the
commands above are the authoritative way to verify the checked-out source.

## DD4 verification baseline

In the recorded DD4 run, the five C test executables passed 137/137 checks and
the command-line integration script passed 11/11 assertions. The recorded
AddressSanitizer and UndefinedBehaviorSanitizer run reported no diagnostics.
See the `DD4_*_EVIDENCE.txt` files for the captured output and rerun `make check`
to verify the current checkout.
