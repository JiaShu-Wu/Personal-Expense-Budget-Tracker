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
