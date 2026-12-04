#include "data/config.h"
#include "data/frontable_cache.h"
#include "menus/current_fronters_menu.h"
#include "menus/custom_fronts_menu.h"
#include "menus/error_menu.h"
#include "menus/main_menu.h"
#include "menus/members_menu.h"
#include "menus/settings_menu.h"
#include "menus/setup_prompt_menu.h"
#include "messaging/messaging.h"
#include "tools/tick_manager.h"
#include <pebble.h>

static void connection_handler(bool connected) {
    if (connected) {
        window_stack_pop_all(false);

        if (settings_get()->api_key_valid) {
            APP_LOG(APP_LOG_LEVEL_INFO, "Phone reconnected, pushing main menu!");
            main_menu_push();
        } else {
            APP_LOG(APP_LOG_LEVEL_INFO, "Phone reconnected but api key invalid, pushing setup menu!");
            setup_prompt_menu_push();
        }
    } else {
        APP_LOG(APP_LOG_LEVEL_INFO, "Phone disconnected, pushing disconnected menu!");
        error_menu_show("phone is not\nconnected :[");
    }
}

static void init() {
    // baha thanks for checking out the source code too <3
    APP_LOG(APP_LOG_LEVEL_INFO, "Hi friend, thank you for using plurble! I hope you are having a lovely day <3");

    // debug functions for testing different memory setups
    // cache_persist_print_footprint();
    // cache_persist_delete();

    tick_manager_init();
    messaging_init();
    settings_load();
    frontable_cache_init(settings_get()->show_pfp);
    if (cache_persist_load()) {
        main_menu_mark_members_loaded();
        main_menu_mark_custom_fronts_loaded();
        main_menu_mark_fronters_loaded();
        members_menu_create_groups();
        members_menu_refresh_groupless_members();
    }

    connection_service_subscribe((ConnectionHandlers) {
        .pebble_app_connection_handler = connection_handler
    });

    // push the appropriate menu depending on current watch connection status
    connection_handler(connection_service_peek_pebble_app_connection());

    main_menu_update_fetch_status(true);
}

static void deinit() {
    settings_save(false);
    cache_persist_store();

    connection_service_unsubscribe();
    tick_manager_deinit();

    members_menu_deinit();
    custom_fronts_menu_deinit();
    current_fronters_menu_deinit();
    main_menu_deinit();
    frontable_cache_deinit();
    settings_menu_deinit();
    error_menu_deinit();

    setup_prompt_menu_remove();
}

int main() {
    init();
    app_event_loop();
    deinit();
}
