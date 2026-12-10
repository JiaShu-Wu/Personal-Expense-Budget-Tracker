# Personal Expense & Budget Tracker — DD1 Foundation

A C11 menu-driven application scaffold for the Personal Expense & Budget Tracker.
This first development stage implements the enum-based finite state machine (FSM),
persistent main loop, robust menu input handling, exit confirmation, and independent
FSM transition tests. Transaction and budget features are placeholders at this stage.

## Requirements

- GCC or another C11-compatible compiler
- GNU Make

## Build

```bash
make
```

## Run

```bash
./expense_tracker
```

or:

```bash
make run
```

## Test

The test executable is separate from the interactive application. It calls the
non-interactive FSM helper functions directly and does not launch the CLI.

```bash
make test
```

## Clean generated executables

```bash
make clean
```

## Current development scope

Implemented:

- `enum` states for the main menu, application modes, exit confirmation and exit
- persistent main loop that ends only at the exit state
- menu-choice validation using `fgets` and `strtol`
- safe handling of invalid and overlong input lines
- exit confirmation and safe EOF handling
- separate test executable for FSM state mapping and transitions

Not implemented yet:

- transaction CRUD operations
- financial reports and category analysis
- budget calculations and dashboard
- persistent transaction and budget storage

# Personal Expense & Budget Tracker — DD2 Transaction Management

A C11 menu-driven command-line application. The DD2 stage extends the DD1
finite state machine (FSM) scaffold with in-memory transaction management,
category validation, date and amount validation, and transaction filtering.

## Requirements

- GCC or another C11-compatible compiler
- GNU Make

## Build

```bash
make
```

The build uses `-std=c11 -Wall -Wextra -Wpedantic -Werror` by default.

## Run

```bash
./expense_tracker
```

or:

```bash
make run
```

## Test

The application and test programs are compiled as separate executables.
The tests call non-interactive functions directly and do not launch the CLI.

```bash
make test
```

Run either test suite separately:

```bash
make test-fsm
make test-transactions
```

## DD2 Features Implemented

- Add, view, edit and delete income and expense transactions
- Predefined income and expense categories with type/category compatibility checks
- Filter transactions by month, transaction type and category
- Unique, incrementing transaction IDs
- Monetary values stored as integer cents
- Strict amount parsing with at most two decimal places
- Calendar-date validation, including leap years
- Bounded transaction storage with a maximum of 1,000 records
- Input recovery for invalid and overlong command-line entries
- Separate FSM and transaction test executables

## Data and Persistence Status

Transaction records are currently stored in memory for the duration of one
application session. File persistence is planned for a later development stage.
Monthly financial reports and budget management are also not implemented yet.

## Source Layout

- `main.c`, `app.c`, `app_state.c`: program entry, FSM loop and state helpers
- `ui.c`, `ui.h`: interactive input and terminal output
- `transaction.c`, `transaction.h`: non-interactive transaction operations
- `validation.c`, `validation.h`: date and monetary input parsing
- `app_types.h`: shared enums and data structures
- `tests/`: independent test programs
- `Makefile`: build, run and test commands

# Personal Expense & Budget Tracker — DD3 Financial Management

A C11 menu-driven command-line application for recording transactions,
reviewing monthly finances, monitoring spending budgets, and retaining data
between application sessions.

## Requirements

- GCC or another C11-compatible compiler
- GNU Make

## Build and run

```bash
make
./expense_tracker
```

Or use `make run` to build and start the application.

## Automated tests

The main application and each test suite are compiled as separate executables.
Tests call non-interactive functions directly; they do not launch the CLI.

```bash
make test
```

Individual suites can be run with:

```bash
make test-fsm
make test-transactions
make test-reports
make test-budget
make test-storage
```

## Features implemented

- Enum-based FSM with a persistent main loop and explicit exit confirmation
- Add, view, edit, delete and filter income/expense transactions
- Predefined categories with transaction-type/category validation
- Calendar-date and monetary-input validation
- Monthly income, expense, net-balance and category-spending reports
- One monthly spending budget per calendar month, with update confirmation
- Budget health status: HEALTHY (<80%), WARNING (80% to <100%), EXCEEDED (>=100%)
- ASCII budget progress bar and overspending alert
- Automatic loading at startup and saving after application operations
- Transaction descriptions safely encoded in the text data file
- Bounded arrays: up to 1,000 transactions and 1,000 monthly budgets

## Data storage

The application uses the current working directory and creates two files:

- `transactions.txt` — transaction records
- `budgets.txt` — monthly budget records

If these files do not exist, the application starts with empty data. The files
include version headers. Descriptions are percent-encoded where needed so that
delimiters and control characters do not corrupt the record format. Do not
manually edit the files unless you preserve their format.

The application writes temporary files and renames them into place when saving.
Keep backups of important data files. The two files are saved separately, so a
filesystem error during a save could leave one file newer than the other.

## Source layout

- `main.c`, `app.c`, `app_state.c` — entry point, FSM loop and state helpers
- `ui.c`, `ui.h` — interactive prompts and terminal output
- `transaction.c`, `transaction.h` — non-interactive transaction operations
- `report.c`, `report.h` — monthly financial calculations and category totals
- `budget.c`, `budget.h` — monthly budget records and budget-health calculations
- `storage.c`, `storage.h` — versioned text-file loading and saving
- `validation.c`, `validation.h` — date and monetary input parsing
- `app_types.h` — shared enums, structures and result types
- `tests/` — independent FSM, transaction, report, budget and storage tests
- `Makefile` — application and test build rules

## Current limitations

- The application supports one currency (SGD presentation) and does not perform
  foreign-exchange conversion.
- Category definitions are predefined and cannot be edited by the user.
- There is one overall monthly budget, not separate budgets per category.
- Data files are local to the working directory; there is no cloud backup.
- Transaction and budget capacity is limited to 1,000 records each.

## DD3 test summary

The current test suites cover FSM behaviour, transaction operations, monthly
reports, budget thresholds/capacity, and file persistence. Run `make test` to
reproduce the actual test results on your system.

The current development version's five suites contain 137 automated checks
(15 FSM, 55 transaction, 22 report, 28 budget and 17 storage checks). The
provided `DD3_TEST_OUTPUT.txt` records the run; reproduce it with `make test`.
