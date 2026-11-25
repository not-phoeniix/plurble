#pragma once

#include "index_list.h"
#include <pebble.h>

#define GROUP_SYSTEM_MAX_GROUPS 32
#define GROUP_NAME_LENGTH 32

typedef uint16_t Group;
#define GROUP_INVALID UINT16_MAX

typedef struct {
    Group* g_parent;
    char* g_name;
    GColor* g_color;
    // bit taboo to put more pointers/non-raw-data into
    //   a system but it's chill we can refactor lator
    IndexList* g_frontables;

    uint16_t max_size;
    uint16_t count;
} GroupSystem;

typedef struct {
    const char* name;
    GColor color;
    Group parent_idx;
    const IndexList* frontables;
} GroupData;

void group_system_create(uint16_t max_size, GroupSystem* out_gs);
void group_system_destroy(GroupSystem* system);
Group group_system_add_group(GroupSystem* system, const GroupData* data);
Group group_system_add_group_copy(
    GroupSystem* dest_sys,
    const GroupSystem* src_sys,
    Group src_g
);
GroupData group_get_data(const GroupSystem* system, Group g);
void group_set_data(GroupSystem* system, Group g, const GroupData* data);
void group_system_clear(GroupSystem* system);
const char* group_get_name(const GroupSystem* system, Group g);
