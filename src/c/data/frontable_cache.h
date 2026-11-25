#pragma once

#include "../frontables/frontable_system.h"
#include "../frontables/group_system.h"
#include "../frontables/index_list.h"

const IndexList* cache_get_members_list();
const IndexList* cache_get_custom_fronts_list();
const IndexList* cache_get_current_fronters_list();
Frontable cache_get_first_fronter();
Frontable cache_get_frontable(uint32_t hash);

const FrontableSystem* cache_get_frontables();
Frontable cache_add_frontable(const FrontableData* data);
void cache_replace_frontable(const FrontableData* data, Frontable f);
void cache_set_frontable_count(uint16_t count);
void cache_clear_frontables();
void cache_add_current_fronter(uint32_t hash, uint32_t start_time);
void cache_clear_current_fronters();

const GroupSystem* cache_get_groups();
Group cache_add_group(const GroupData* data);
void cache_replace_group(const GroupData* data, Group g);
void cache_set_group_count(uint16_t count);
void cache_clear_groups();

void cache_update_group_frontable_lists();
// Frontable cache_queue_add_frontable(const FrontableData* data);
// Group cache_queue_add_group(const GroupData* data);
void cache_queue_add_current_fronter(uint32_t hash, uint32_t start_time);
// void cache_queue_flush_frontables();
// void cache_queue_flush_groups();
void cache_queue_flush_current_fronters();

void cache_persist_store();
bool cache_persist_load();
void cache_persist_delete();
void cache_persist_print_footprint();

void frontable_cache_init();
void frontable_cache_deinit();
