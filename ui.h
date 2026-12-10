#ifndef UI_H
#define UI_H

#include <stdbool.h>
#include "app_types.h"

void ui_print_welcome(void);
void ui_print_main_menu(void);
void ui_print_invalid_menu_choice(void);
void ui_print_goodbye(void);

/* Return false only when input reaches EOF. Invalid lines set choice to -1. */
bool ui_read_menu_choice(int *choice);

/* Transaction-management screens. Return false if input reaches EOF. */
bool ui_handle_add_transaction(AppData *data);
bool ui_handle_view_transactions(const AppData *data);
bool ui_handle_edit_transaction(AppData *data);
bool ui_handle_delete_transaction(AppData *data);
bool ui_handle_filter_transactions(const AppData *data);
bool ui_handle_monthly_report(const AppData *data);
bool ui_handle_set_budget(AppData *data);
bool ui_handle_budget_dashboard(const AppData *data);

/* Return false on EOF; otherwise write the user's yes/no answer. */
bool ui_confirm_yes_no(const char *prompt, bool *confirmed);
bool ui_confirm_exit(bool *confirmed);
bool ui_wait_for_enter(void);

#endif
