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
void cache_replace_frontable(const FrontableData* data, Frontable f);
void cache_set_frontable_count(uint16_t count);
void cache_clear_frontables();
void cache_add_current_fronter(uint32_t hash, uint32_t start_time);
void cache_clear_current_fronters();

const GroupSystem* cache_get_groups();
void cache_replace_group(const GroupData* data, Group g);
void cache_set_group_count(uint16_t count);
void cache_clear_groups();

void cache_pfp_init();
void cache_pfp_deinit();
void cache_set_pfp_indices(const uint8_t* indices, uint16_t start_i, uint16_t count);
void cache_set_pfp_palette(const uint8_t* palette);
const uint8_t* cache_get_pfp_indices();
const uint8_t* cache_get_pfp_palette();
void cache_clear_pfp();

void cache_update_frontable_lists();
void cache_queue_add_current_fronter(uint32_t hash, uint32_t start_time);
void cache_queue_flush_current_fronters();

void cache_persist_store();
bool cache_persist_load();
void cache_persist_delete();
void cache_persist_print_footprint();

void frontable_cache_init(bool init_pfp);
void frontable_cache_deinit();
