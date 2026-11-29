#include "tick_manager.h"

#include <pebble.h>

#define MAX_TICK_CALLBACKS 16

static TickHandler callbacks[MAX_TICK_CALLBACKS];
static uint16_t callback_count = 0;

void tick_manager_register_callback(TickHandler callback) {
    if (callback_count >= MAX_TICK_CALLBACKS) {
        APP_LOG(
            APP_LOG_LEVEL_ERROR,
            "ERR: Cannot register new tick callback, max limit reached!"
        );
    }
    
    callbacks[callback_count++] = callback;
}

static void tick(struct tm* tick_time, TimeUnits units_changed) {
    for (uint16_t i = 0; i < callback_count; i++) {
        callbacks[i](tick_time, units_changed);
    }
}

void tick_manager_init() {
    tick_timer_service_subscribe(SECOND_UNIT, tick);
}

void tick_manager_deinit() {
    tick_timer_service_unsubscribe();
    callback_count = 0;
}
