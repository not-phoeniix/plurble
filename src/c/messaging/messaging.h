#pragma once

#include "../frontables/frontable_system.h"
#include <pebble.h>

void messaging_init();
void messaging_add_to_front(Frontable f);
void messaging_set_as_front(Frontable f);
void messaging_remove_from_front(Frontable f);
void messaging_fetch_data();
void messaging_clear_cache();
