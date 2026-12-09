#include "app.h"

#include "ui.h"

static bool app_handle_feature(App *app, AppState state)
{
    switch (state) {
        case APP_STATE_ADD_TRANSACTION:
            return ui_handle_add_transaction(&app->data);
        case APP_STATE_VIEW_TRANSACTIONS:
            return ui_handle_view_transactions(&app->data);
        case APP_STATE_EDIT_TRANSACTION:
            return ui_handle_edit_transaction(&app->data);
        case APP_STATE_DELETE_TRANSACTION:
            return ui_handle_delete_transaction(&app->data);
        case APP_STATE_FILTER_TRANSACTIONS:
            return ui_handle_filter_transactions(&app->data);
        case APP_STATE_MONTHLY_REPORT:
        case APP_STATE_SET_BUDGET:
        case APP_STATE_BUDGET_DASHBOARD:
            ui_print_feature_placeholder(state);
            return ui_wait_for_enter();
        default:
            return true;
    }
}

void app_run(App *app)
{
    if (app == NULL) {
        return;
    }

    ui_print_welcome();

    while (app->current_state != APP_STATE_EXIT) {
        switch (app->current_state) {
            case APP_STATE_MAIN_MENU: {
                int choice = -1;
                AppState next_state;

                ui_print_main_menu();
                if (!ui_read_menu_choice(&choice)) {
                    app->current_state = APP_STATE_EXIT;
                    break;
                }

                next_state = app_state_from_menu_choice(choice);
                if (next_state == APP_STATE_MAIN_MENU) {
                    ui_print_invalid_menu_choice();
                }
                app->current_state = next_state;
                break;
            }

            case APP_STATE_EXIT_CONFIRMATION: {
                bool confirmed = false;
                if (!ui_confirm_exit(&confirmed)) {
                    app->current_state = APP_STATE_EXIT;
                } else {
                    app->current_state = app_state_after_exit_confirmation(confirmed);
                }
                break;
            }

            case APP_STATE_ADD_TRANSACTION:
            case APP_STATE_VIEW_TRANSACTIONS:
            case APP_STATE_EDIT_TRANSACTION:
            case APP_STATE_DELETE_TRANSACTION:
            case APP_STATE_FILTER_TRANSACTIONS:
            case APP_STATE_MONTHLY_REPORT:
            case APP_STATE_SET_BUDGET:
            case APP_STATE_BUDGET_DASHBOARD:
                if (app_handle_feature(app, app->current_state)) {
                    app->current_state = APP_STATE_MAIN_MENU;
                } else {
                    app->current_state = APP_STATE_EXIT;
                }
                break;

            default:
                app->current_state = APP_STATE_MAIN_MENU;
                break;
        }
    }

    ui_print_goodbye();
}
