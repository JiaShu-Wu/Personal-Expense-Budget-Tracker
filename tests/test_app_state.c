#include "app.h"

#include <stdbool.h>
#include <stdio.h>

static int tests_run = 0;
static int tests_failed = 0;

static void report_state_test(const char *name,
                              AppState expected,
                              AppState actual)
{
    bool passed = (expected == actual);

    ++tests_run;
    if (!passed) {
        ++tests_failed;
    }

    printf("%-34s | Expected: %-22s | Actual: %-22s | %s\n",
           name,
           app_state_name(expected),
           app_state_name(actual),
           passed ? "PASS" : "FAIL");
}

static void report_init_test(void)
{
    App app;
    AppState expected = APP_STATE_MAIN_MENU;

    app_init(&app);
    report_state_test("Initial state is main menu", expected, app.current_state);
}

int main(void)
{
    puts("\nFSM STATE TESTS");
    puts("--------------------------------------------------------------------------");

    report_init_test();
    report_state_test("Menu choice 1 maps to Add", APP_STATE_ADD_TRANSACTION,
                      app_state_from_menu_choice(1));
    report_state_test("Menu choice 2 maps to View", APP_STATE_VIEW_TRANSACTIONS,
                      app_state_from_menu_choice(2));
    report_state_test("Menu choice 3 maps to Edit", APP_STATE_EDIT_TRANSACTION,
                      app_state_from_menu_choice(3));
    report_state_test("Menu choice 4 maps to Delete", APP_STATE_DELETE_TRANSACTION,
                      app_state_from_menu_choice(4));
    report_state_test("Menu choice 5 maps to Filter", APP_STATE_FILTER_TRANSACTIONS,
                      app_state_from_menu_choice(5));
    report_state_test("Menu choice 6 maps to Report", APP_STATE_MONTHLY_REPORT,
                      app_state_from_menu_choice(6));
    report_state_test("Menu choice 7 maps to Set Budget", APP_STATE_SET_BUDGET,
                      app_state_from_menu_choice(7));
    report_state_test("Menu choice 8 maps to Dashboard", APP_STATE_BUDGET_DASHBOARD,
                      app_state_from_menu_choice(8));
    report_state_test("Menu choice 9 maps to Exit Confirmation",
                      APP_STATE_EXIT_CONFIRMATION,
                      app_state_from_menu_choice(9));
    report_state_test("Choice 0 is rejected", APP_STATE_MAIN_MENU,
                      app_state_from_menu_choice(0));
    report_state_test("Choice 10 is rejected", APP_STATE_MAIN_MENU,
                      app_state_from_menu_choice(10));
    report_state_test("Negative choice is rejected", APP_STATE_MAIN_MENU,
                      app_state_from_menu_choice(-1));
    report_state_test("Exit confirmation yes", APP_STATE_EXIT,
                      app_state_after_exit_confirmation(true));
    report_state_test("Exit confirmation no", APP_STATE_MAIN_MENU,
                      app_state_after_exit_confirmation(false));

    puts("--------------------------------------------------------------------------");
    printf("Tests run: %d | Passed: %d | Failed: %d\n",
           tests_run, tests_run - tests_failed, tests_failed);

    return (tests_failed == 0) ? 0 : 1;
}
