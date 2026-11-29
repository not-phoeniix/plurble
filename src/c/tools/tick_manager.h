#pragma once

#include <pebble.h>

void tick_manager_register_callback(TickHandler callback);
void tick_manager_init();
void tick_manager_deinit();
