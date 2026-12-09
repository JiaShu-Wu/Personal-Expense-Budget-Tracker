#ifndef APP_H
#define APP_H

#include <stdbool.h>
#include "app_types.h"

void app_init(App *app);
void app_run(App *app);

AppState app_state_from_menu_choice(int choice);
AppState app_state_after_exit_confirmation(bool confirmed);
const char *app_state_name(AppState state);

#endif

