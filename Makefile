CC       ?= gcc
CFLAGS   ?= -std=c11 -Wall -Wextra -Wpedantic -Werror -g

APP              := expense_tracker
FSM_TEST         := test_app_state
TRANSACTION_TEST := test_transactions
REPORT_TEST      := test_reports
BUDGET_TEST      := test_budget
STORAGE_TEST     := test_storage

APP_SOURCES := main.c app.c app_state.c ui.c transaction.c validation.c \
               report.c budget.c storage.c
FSM_TEST_SOURCES := tests/test_app_state.c app_state.c transaction.c validation.c
TRANSACTION_TEST_SOURCES := tests/test_transactions.c transaction.c validation.c
REPORT_TEST_SOURCES := tests/test_reports.c report.c transaction.c validation.c
BUDGET_TEST_SOURCES := tests/test_budget.c budget.c transaction.c validation.c
STORAGE_TEST_SOURCES := tests/test_storage.c storage.c budget.c transaction.c validation.c

.PHONY: all run test test-fsm test-transactions test-reports test-budget test-storage test-cli check clean

all: $(APP)

$(APP): $(APP_SOURCES) app.h app_types.h ui.h transaction.h validation.h report.h budget.h storage.h
	$(CC) $(CFLAGS) -I. $(APP_SOURCES) -o $@

$(FSM_TEST): $(FSM_TEST_SOURCES) app.h app_types.h transaction.h validation.h
	$(CC) $(CFLAGS) -I. $(FSM_TEST_SOURCES) -o $@

$(TRANSACTION_TEST): $(TRANSACTION_TEST_SOURCES) app_types.h transaction.h validation.h
	$(CC) $(CFLAGS) -I. $(TRANSACTION_TEST_SOURCES) -o $@

$(REPORT_TEST): $(REPORT_TEST_SOURCES) app_types.h report.h transaction.h validation.h
	$(CC) $(CFLAGS) -I. $(REPORT_TEST_SOURCES) -o $@

$(BUDGET_TEST): $(BUDGET_TEST_SOURCES) app_types.h budget.h transaction.h validation.h
	$(CC) $(CFLAGS) -I. $(BUDGET_TEST_SOURCES) -o $@

$(STORAGE_TEST): $(STORAGE_TEST_SOURCES) app_types.h storage.h budget.h transaction.h validation.h
	$(CC) $(CFLAGS) -I. $(STORAGE_TEST_SOURCES) -o $@

run: $(APP)
	./$(APP)

test-fsm: $(FSM_TEST)
	./$(FSM_TEST)

test-transactions: $(TRANSACTION_TEST)
	./$(TRANSACTION_TEST)

test-reports: $(REPORT_TEST)
	./$(REPORT_TEST)

test-budget: $(BUDGET_TEST)
	./$(BUDGET_TEST)

test-storage: $(STORAGE_TEST)
	./$(STORAGE_TEST)

test-cli: $(APP)
	sh ./tests/test_cli_integration.sh "$(CURDIR)/$(APP)"

test: test-fsm test-transactions test-reports test-budget test-storage test-cli

check:
	$(MAKE) clean
	$(MAKE) all
	$(MAKE) test

clean:
	rm -f $(APP) $(FSM_TEST) $(TRANSACTION_TEST) $(REPORT_TEST) $(BUDGET_TEST) $(STORAGE_TEST)
	rm -f dd3_test_transactions.dat dd3_test_budgets.dat dd3_test_transactions.dat.tmp dd3_test_budgets.dat.tmp
	rm -f dd3_corrupt_transactions.dat dd3_corrupt_budgets.dat
