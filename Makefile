CC      ?= gcc
CFLAGS  ?= -std=c11 -Wall -Wextra -Wpedantic -Werror -g

APP             := expense_tracker
FSM_TEST        := test_app_state
TRANSACTION_TEST := test_transactions

APP_SOURCES := main.c app.c app_state.c ui.c transaction.c validation.c
FSM_TEST_SOURCES := tests/test_app_state.c app_state.c transaction.c validation.c
TRANSACTION_TEST_SOURCES := tests/test_transactions.c transaction.c validation.c

.PHONY: all run test test-fsm test-transactions clean

all: $(APP)

$(APP): $(APP_SOURCES) app.h app_types.h ui.h transaction.h validation.h
	$(CC) $(CFLAGS) -I. $(APP_SOURCES) -o $@

$(FSM_TEST): $(FSM_TEST_SOURCES) app.h app_types.h transaction.h validation.h
	$(CC) $(CFLAGS) -I. $(FSM_TEST_SOURCES) -o $@

$(TRANSACTION_TEST): $(TRANSACTION_TEST_SOURCES) app_types.h transaction.h validation.h
	$(CC) $(CFLAGS) -I. $(TRANSACTION_TEST_SOURCES) -o $@

run: $(APP)
	./$(APP)

test-fsm: $(FSM_TEST)
	./$(FSM_TEST)

test-transactions: $(TRANSACTION_TEST)
	./$(TRANSACTION_TEST)

test: test-fsm test-transactions

clean:
	rm -f $(APP) $(FSM_TEST) $(TRANSACTION_TEST)
