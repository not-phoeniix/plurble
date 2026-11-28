#include "group_system.h"
#include "../prefs.h"
#include "../tools/string_tools.h"

void group_system_create(uint16_t max_size, GroupSystem* out_gs) {
    out_gs->max_size = max_size;
    out_gs->count = 0;
    out_gs->g_parent = malloc(sizeof(Group) * out_gs->max_size);
    out_gs->g_name = malloc(sizeof(char) * GROUP_NAME_LENGTH * out_gs->max_size);
    out_gs->g_color = malloc(sizeof(GColor) * out_gs->max_size);
    out_gs->g_frontables = malloc(sizeof(IndexList) * out_gs->max_size);

    for (Group g = 0; g < out_gs->max_size; g++) {
        index_list_create(&out_gs->g_frontables[g]);
    }
}

void group_system_destroy(GroupSystem* system) {
    for (Group g = 0; g < system->max_size; g++) {
        index_list_destroy(&system->g_frontables[g]);
    }

    free(system->g_parent);
    free(system->g_name);
    free(system->g_color);
    free(system->g_frontables);

    memset(system, 0, sizeof(GroupSystem));
}

Group group_system_add_group(GroupSystem* system, const GroupData* data) {
    if (system->count >= system->max_size) {
        return GROUP_INVALID;
    }

    Group g = system->count++;

    string_safe_copy(
        &system->g_name[g * GROUP_NAME_LENGTH],
        data->name,
        GROUP_NAME_LENGTH
    );

    system->g_parent[g] = data->parent_idx;
    system->g_color[g] = data->color;

    index_list_clear(&system->g_frontables[g]);

    return g;
}

Group group_system_add_group_copy(
    GroupSystem* dest_sys,
    const GroupSystem* src_sys,
    Group src_g
) {
    if (dest_sys->count >= dest_sys->max_size) {
        return GROUP_INVALID;
    }

    Group g = dest_sys->count++;

    strncpy(
        &dest_sys->g_name[g * GROUP_NAME_LENGTH],
        &src_sys->g_name[src_g * GROUP_NAME_LENGTH],
        GROUP_NAME_LENGTH
    );

    dest_sys->g_parent[g] = src_sys->g_parent[src_g];
    dest_sys->g_color[g] = src_sys->g_color[src_g];
    index_list_duplicate(&dest_sys->g_frontables[g], &src_sys->g_frontables[src_g]);

    return g;
}

GroupData group_get_data(const GroupSystem* system, Group g) {
    return (GroupData) {
        .name = group_get_name(system, g),
        .color = system->g_color[g],
        .parent_idx = system->g_parent[g],
        .frontables = &system->g_frontables[g],
    };
}

void group_set_data(GroupSystem* system, Group g, const GroupData* data) {
    string_safe_copy(
        &system->g_name[g * GROUP_NAME_LENGTH],
        data->name,
        GROUP_NAME_LENGTH
    );
    system->g_color[g] = data->color;
    system->g_parent[g] = data->parent_idx;
    if (data->frontables != NULL) {
        index_list_duplicate(&system->g_frontables[g], data->frontables);
    } else {
        index_list_clear(&system->g_frontables[g]);
    }
}

void group_system_clear(GroupSystem* system) {
    system->count = 0;
}

const char* group_get_name(const GroupSystem* system, Group g) {
    return &system->g_name[g * GROUP_NAME_LENGTH];
}

bool group_valid(const GroupSystem* system, Group g) {
    return g != GROUP_INVALID && g < system->count;
}
