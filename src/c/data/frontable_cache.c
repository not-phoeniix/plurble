#include "frontable_cache.h"
#include "../data/persist_keys.h"
#include "../tools/string_tools.h"

// tweak these to adjust how much memory is allocated
// #define MAX_CACHED_FRONTABLES 64
#define MAX_CACHED_FRONTABLES 96
#define MAX_CACHED_PRONOUNS 16
#define MAX_CACHED_GROUPS GROUP_SYSTEM_MAX_GROUPS
#define COMPRESSED_NAME_LENGTH 20
// #define COMPRESSED_NAME_LENGTH 16
#define COMPRESSED_PRONOUNS_LENGTH 11

#define FRONTABLE_QUEUE_SIZE FRONTABLE_SYSTEM_MAX_FRONTABLES
#define GROUP_QUEUE_SIZE GROUP_SYSTEM_MAX_GROUPS
#define CURRENT_FRONTER_QUEUE_SIZE 100

// ~~~ current memory footprint ~~~
//
// max memory taken up by pronoun map:
//   MAX_CACHED_PRONOUNS * (COMPRESSED_PRONOUNS_LENGTH) == 176 bytes
//
// max memory taken up by frontables:
//   sizeof(CompressedFrontable) * MAX_CACHED_FRONTABLES == 3072 bytes
//   ^ this should equate to 12 chunks stored
//
// max memory taken up by groups:
//   sizeof(CompressedGroup) * MAX_CACHED_GROUPS == 704 bytes
//
// total memory footprint: 3952 bytes <3

typedef struct CompressedFrontable {
    char name[COMPRESSED_NAME_LENGTH];
    uint32_t hash;
    uint32_t group_bit_field;
    uint8_t pronoun_index;
    uint8_t packed_data;
} CompressedFrontable;

typedef struct CompressedGroup {
    char name[COMPRESSED_NAME_LENGTH];
    uint8_t color_argb;
    uint8_t parent_index;
} CompressedGroup;

typedef struct CurrentFrontData {
    uint32_t hash;
    uint32_t start_time;
} CurrentFrontData;

// TODO: command cache for frontable tracking for when phone gets disconnected
// typedef struct {
//     uint32_t hash;
//     time_t time;
//     uint8_t type;
// } Command;

static FrontableSystem frontables;
static IndexList members;
static IndexList custom_fronts;
static IndexList current_fronters;
static GroupSystem groups;

// static Frontable** frontable_queue = NULL;
// static uint16_t frontable_queue_count = 0;
// static Group** group_queue = NULL;
// static uint16_t group_queue_count = 0;
// static FrontableSystem frontable_queue;
// static GroupSystem group_queue;
static CurrentFrontData* current_fronter_queue = NULL;
static uint16_t current_fronter_queue_count = 0;

const IndexList* cache_get_members_list() { return &members; }
const IndexList* cache_get_custom_fronts_list() { return &custom_fronts; }
const IndexList* cache_get_current_fronters_list() { return &current_fronters; }
Frontable cache_get_first_fronter() {
    if (current_fronters.count == 0) {
        return FRONTABLE_INVALID;
    }

    return current_fronters.data[0];
}

Frontable cache_get_frontable(uint32_t hash) {
    //! using just iteration to search isn't the best idea...
    //!   for the future, since we have hashes for each frontable:
    //!   make a hash map maybe !!!!
    // TODO: implement a hash map for frontable lookup

    Frontable found_frontable = FRONTABLE_INVALID;
    for (Frontable f = 0; f < frontables.count; f++) {
        bool match = frontables.f_hash[f] == hash;
        found_frontable = (found_frontable * !match) + (f * match);
    }

    return found_frontable;
}

const FrontableSystem* cache_get_frontables() {
    return &frontables;
}

Frontable cache_add_frontable(const FrontableData* data) {
    Frontable f = frontable_system_add_frontable(&frontables, data);

    if (f != FRONTABLE_INVALID) {
        if (frontable_packed_data_get_is_custom(data->packed_data)) {
            index_list_add(&custom_fronts, f);
        } else {
            index_list_add(&members, f);
        }
    } else {
        APP_LOG(
            APP_LOG_LEVEL_ERROR,
            "ERROR! Cannot add frontable '%s' to cache, limit has been reached!",
            data->name
        );
    }

    return f;
}

void cache_replace_frontable(const FrontableData* data, Frontable f) {
    frontable_set_data(&frontables, f, data);
}

void cache_set_frontable_count(uint16_t count) {
    frontables.count = count;
}

void cache_clear_frontables() {
    frontable_system_clear(&frontables);
    index_list_clear(&members);
    index_list_clear(&custom_fronts);
}

void cache_add_current_fronter(uint32_t hash, uint32_t start_time) {
    Frontable f = cache_get_frontable(hash);
    if (f == FRONTABLE_INVALID) {
        APP_LOG(
            APP_LOG_LEVEL_ERROR,
            "ERROR: cannot add frontable hash '%lu' to current fronters, hash invalid!",
            hash
        );
        return;
    }

    frontables.f_time_started_fronting[f] = start_time;
    frontable_set_is_fronting(&frontables, f, true);
    index_list_add(&current_fronters, f);
}

void cache_clear_current_fronters() {
    for (uint16_t i = 0; i < current_fronters.count; i++) {
        frontable_set_is_fronting(
            &frontables,
            current_fronters.data[i],
            false
        );
    }

    index_list_clear(&current_fronters);
}

const GroupSystem* cache_get_groups() {
    return &groups;
}

Group cache_add_group(const GroupData* data) {
    Group g = group_system_add_group(&groups, data);

    if (g == GROUP_INVALID) {
        APP_LOG(
            APP_LOG_LEVEL_ERROR,
            "ERROR! Cannot add group '%s' to cache, limit has been reached!",
            data->name
        );
    }

    return g;
}

void cache_replace_group(const GroupData* data, Group g) {
    group_set_data(&groups, g, data);
}

void cache_set_group_count(uint16_t count) {
    groups.count = count;
}

void cache_clear_groups() {
    group_system_clear(&groups);
}

void cache_update_group_frontable_lists() {
    // clear all group frontable lists
    for (Group g = 0; g < groups.count; g++) {
        index_list_clear(&groups.g_frontables[g]);
    }

    // add members to their respective groups after clearing
    for (uint16_t i = 0; i < members.count; i++) {
        Frontable f = members.data[i];
        uint32_t group_bit_field = frontables.f_group_bit_field[f];

        for (uint16_t g = 0; g < groups.count; g++) {
            if (((group_bit_field >> g) & 1) != 0) {
                index_list_add(&groups.g_frontables[g], f);
            }
        }
    }
}

// Frontable cache_queue_add_frontable(const FrontableData* data) {
//     Frontable f = frontable_system_add_frontable(&frontable_queue, data);

//     if (f == FRONTABLE_INVALID) {
//         APP_LOG(
//             APP_LOG_LEVEL_WARNING,
//             "WARNING: Cannot add to frontable queue, max count has been reached!"
//         );
//     }

//     return f;
// }

// Group cache_queue_add_group(const GroupData* data) {
//     Group g = group_system_add_group(&group_queue, data);

//     if (g == GROUP_INVALID) {
//         APP_LOG(
//             APP_LOG_LEVEL_WARNING,
//             "WARNING: Cannot add to group queue, max count has been reached!"
//         );
//     }

//     return g;
// }

void cache_queue_add_current_fronter(uint32_t hash, uint32_t start_time) {
    if (current_fronter_queue_count >= CURRENT_FRONTER_QUEUE_SIZE) {
        APP_LOG(
            APP_LOG_LEVEL_WARNING,
            "WARNING: Cannot add to current fronter queue, max count has been reached!"
        );
        return;
    }

    current_fronter_queue[current_fronter_queue_count++] = (CurrentFrontData) {
        .hash = hash,
        .start_time = start_time
    };
}

// void cache_queue_flush_frontables() {
//     // clear previous frontables in main list
//     cache_clear_frontables();

//     for (Frontable f = 0; f < frontable_queue.count; f++) {
//         // if current frontable is a member, add it to its groups
//         if (!frontable_get_is_custom(&frontable_queue, f)) {
//             for (Group g = 0; g < groups.count; g++) {
//                 uint32_t group_bit_field = frontable_queue.f_group_bit_field[f];

//                 // check bit field, if flag at that given index is 1
//                 //   add to the group at that index
//                 if (((group_bit_field >> g) & 1) != 0) {
//                     index_list_add(&groups.g_frontables[g], f);
//                 }
//             }
//         }

//         // copy frontable from queue system to actual system
//         Frontable dest_f = frontable_system_add_frontable_copy(
//             &frontables,
//             &frontable_queue,
//             f
//         );

//         if (dest_f != FRONTABLE_INVALID) {
//             if (frontable_get_is_custom(&frontables, dest_f)) {
//                 index_list_add(&custom_fronts, f);
//             } else {
//                 index_list_add(&members, f);
//             }
//         } else {
//             APP_LOG(
//                 APP_LOG_LEVEL_ERROR,
//                 "Frontable %s could not be copied from queue to main system!",
//                 frontable_get_name(&frontable_queue, f)
//             );
//         }
//     }

//     frontable_system_clear(&frontable_queue);
// }

// void cache_queue_flush_groups() {
//     cache_clear_groups();

//     for (Group g = 0; g < group_queue.count; g++) {
//         group_system_add_group_copy(&groups, &group_queue, g);
//     }

//     group_system_clear(&group_queue);
// }

void cache_queue_flush_current_fronters() {
    cache_clear_current_fronters();

    for (uint16_t i = 0; i < current_fronter_queue_count; i++) {
        CurrentFrontData data = current_fronter_queue[i];
        cache_add_current_fronter(data.hash, data.start_time);
    }

    current_fronter_queue_count = 0;
}

static void store_pronoun_map(char* pronoun_map, size_t pronoun_map_size) {
    uint16_t pronoun_index = 0;

    for (uint16_t i = 0; i < members.count; i++) {
        Frontable f = members.data[i];
        const char* f_pronouns = frontable_get_pronouns(&frontables, f);

        bool pronouns_exist = false;
        for (uint16_t j = 0; j < MAX_CACHED_PRONOUNS; j++) {
            const char* map_pronouns = pronoun_map + (j * (COMPRESSED_PRONOUNS_LENGTH));
            if (string_start_same(f_pronouns, map_pronouns)) {
                pronouns_exist = true;
                break;
            }
        }

        // add to array if they haven't been cached yet
        if (!pronouns_exist && pronoun_index < MAX_CACHED_PRONOUNS) {
            string_safe_copy(
                pronoun_map + (pronoun_index * COMPRESSED_PRONOUNS_LENGTH),
                f_pronouns,
                COMPRESSED_PRONOUNS_LENGTH
            );
            pronoun_index++;
        }
    }

    persist_write_data(PRONOUNS_KEY, pronoun_map, pronoun_map_size);
}

static void store_frontables(char* pronoun_map) {
    CompressedFrontable* frontables_to_store = (CompressedFrontable*)malloc(
        sizeof(CompressedFrontable) * MAX_CACHED_FRONTABLES
    );
    uint16_t frontable_index = 0;

    // convert custom fronts into compressed frontables
    for (uint16_t i = 0; i < custom_fronts.count; i++) {
        if (frontable_index >= MAX_CACHED_FRONTABLES) break;

        Frontable f = custom_fronts.data[i];

        frontables_to_store[frontable_index] = (CompressedFrontable) {
            .hash = frontables.f_hash[f],
            .packed_data = frontables.f_hash[f],
            .pronoun_index = 0,
            .group_bit_field = 0
        };
        string_safe_copy(
            frontables_to_store[frontable_index].name,
            frontable_get_name(&frontables, f),
            COMPRESSED_NAME_LENGTH
        );

        frontable_index++;
    }

    // convert members into compressed frontables
    for (uint16_t i = 0; i < members.count; i++) {
        if (frontable_index >= MAX_CACHED_FRONTABLES) break;

        Frontable f = members.data[i];
        const char* f_pronouns = frontable_get_pronouns(&frontables, f);

        // find index of pronouns, pronoun_index counts the
        //   number of stored pronouns at this point
        uint8_t pronoun_index = 0;
        for (uint16_t j = 0; j < MAX_CACHED_PRONOUNS; j++) {
            const char* map_pronouns = pronoun_map + (j * COMPRESSED_PRONOUNS_LENGTH);
            if (string_start_same(f_pronouns, map_pronouns)) {
                pronoun_index = j + 1;
                break;
            }
        }

        frontables_to_store[frontable_index] = (CompressedFrontable) {
            .hash = frontables.f_hash[f],
            .packed_data = frontables.f_packed_data[f],
            .pronoun_index = pronoun_index,
            .group_bit_field = frontables.f_group_bit_field[f],
        };
        string_safe_copy(
            frontables_to_store[frontable_index].name,
            frontable_get_name(&frontables, f),
            COMPRESSED_NAME_LENGTH
        );

        frontable_index++;
    }

    // store chunks
    int32_t remaining_frontables = frontable_index;
    persist_write_int(FRONTABLES_NUM_KEY, remaining_frontables);
    uint16_t index_offset = 0;
    for (uint32_t key = FRONTABLES_KEY_MIN; key <= FRONTABLES_KEY_MAX; key++) {
        if (remaining_frontables <= 0) break;

        uint16_t num_to_store = PERSIST_DATA_MAX_LENGTH / sizeof(CompressedFrontable);
        if (num_to_store > remaining_frontables) num_to_store = remaining_frontables;
        uint16_t size = num_to_store * sizeof(CompressedFrontable);

        persist_write_data(key, &frontables_to_store[index_offset], size);

        index_offset += num_to_store;
        remaining_frontables -= num_to_store;
    }

    free(frontables_to_store);
}

static void store_groups() {
    CompressedGroup* groups_to_store = malloc(
        sizeof(CompressedGroup) * MAX_CACHED_GROUPS
    );

    // convert cached groups into compressed groups
    uint16_t group_index = 0;
    for (Group g = 0; g < groups.count; g++) {
        if (group_index >= MAX_CACHED_GROUPS) break;

        groups_to_store[group_index] = (CompressedGroup) {
            .color_argb = groups.g_color[g].argb,
            .parent_index = (uint8_t)(groups.g_parent[g] + 1)
        };
        string_safe_copy(
            groups_to_store[group_index].name,
            group_get_name(&groups, g),
            COMPRESSED_NAME_LENGTH
        );

        group_index++;
    }

    // store chunks
    int32_t remaining_groups = group_index;
    persist_write_int(GROUPS_NUM_KEY, remaining_groups);
    uint16_t index_offset = 0;
    for (uint32_t key = GROUPS_KEY_MIN; key <= GROUPS_KEY_MAX; key++) {
        if (remaining_groups <= 0) break;

        uint16_t num_to_store = PERSIST_DATA_MAX_LENGTH / sizeof(CompressedGroup);
        if (num_to_store > remaining_groups) num_to_store = remaining_groups;
        uint16_t size = num_to_store * sizeof(CompressedFrontable);

        persist_write_data(key, &groups_to_store[index_offset], size);

        index_offset += num_to_store;
        remaining_groups -= num_to_store;
    }

    free(groups_to_store);
}

static void load_frontables(const char* pronoun_map) {
    CompressedFrontable* cached_frontables = (CompressedFrontable*)malloc(
        sizeof(CompressedFrontable) * MAX_CACHED_FRONTABLES
    );
    int32_t num_frontables = persist_read_int(FRONTABLES_NUM_KEY);

    // retrieve chunks from storage
    int32_t remaining_frontables = num_frontables;
    uint16_t index_offset = 0;
    for (uint32_t key = FRONTABLES_KEY_MIN; key <= FRONTABLES_KEY_MAX; key++) {
        if (remaining_frontables <= 0) break;

        uint16_t num_to_load = PERSIST_DATA_MAX_LENGTH / sizeof(CompressedFrontable);
        if (num_to_load > remaining_frontables) num_to_load = remaining_frontables;
        uint16_t size = num_to_load * sizeof(CompressedFrontable);

        persist_read_data(key, &cached_frontables[index_offset], size);

        index_offset += num_to_load;
        remaining_frontables -= num_to_load;
    }

    // load frontables from stored compressed data
    for (int32_t i = 0; i < num_frontables; i++) {
        const CompressedFrontable* cached = &cached_frontables[i];

        char pronouns[FRONTABLE_PRONOUNS_LENGTH] = "";
        if (cached->pronoun_index > 0) {
            uint16_t index = cached->pronoun_index - 1;
            string_safe_copy(
                pronouns,
                &pronoun_map[index * (COMPRESSED_PRONOUNS_LENGTH)],
                FRONTABLE_PRONOUNS_LENGTH
            );
        }

        FrontableData data = (FrontableData) {
            .name = cached->name,
            .pronouns = pronouns,
            .hash = cached->hash,
            .group_bit_field = cached->group_bit_field,
            // TODO: cache time started fronting too
            .time_started_fronting = 0,
            .packed_data = cached->packed_data,
        };

        Frontable f = cache_add_frontable(&data);
        if (frontable_get_is_fronting(&frontables, f)) {
            cache_add_current_fronter(frontables.f_hash[f], 0);
        }
    }

    cache_update_group_frontable_lists();

    free(cached_frontables);
}

static void load_groups() {
    CompressedGroup* cached_groups = malloc(
        sizeof(CompressedGroup) * MAX_CACHED_GROUPS
    );
    int32_t num_groups = persist_read_int(GROUPS_NUM_KEY);

    // retrieve chunks from storage
    int32_t remaining_groups = num_groups;
    uint16_t index_offset = 0;
    for (uint32_t key = GROUPS_KEY_MIN; key <= GROUPS_KEY_MAX; key++) {
        if (remaining_groups <= 0) break;

        uint16_t num_to_load = PERSIST_DATA_MAX_LENGTH / sizeof(CompressedGroup);
        if (num_to_load > remaining_groups) num_to_load = remaining_groups;
        uint16_t size = num_to_load * sizeof(CompressedGroup);

        persist_read_data(key, &cached_groups[index_offset], size);

        index_offset += num_to_load;
        remaining_groups -= num_to_load;
    }

    // load groups from compressed data
    for (int32_t i = 0; i < num_groups; i++) {
        CompressedGroup* cached = &cached_groups[i];

        GroupData data = (GroupData) {
            .name = cached->name,
            .color = {cached->color_argb},
            .parent_idx = cached->parent_index,
        };

        cache_add_group(&data);
    }

    free(cached_groups);
}

void cache_persist_store() {
    APP_LOG(APP_LOG_LEVEL_INFO, "Attempting to store frontable cache into persistent storage...");

    size_t map_size = sizeof(char) * MAX_CACHED_PRONOUNS * (COMPRESSED_PRONOUNS_LENGTH);
    char* pronoun_map = (char*)malloc(map_size);
    memset(pronoun_map, '\0', map_size);

    store_pronoun_map(pronoun_map, map_size);
    store_frontables(pronoun_map);
    store_groups();

    free(pronoun_map);

    APP_LOG(APP_LOG_LEVEL_INFO, "Frontable cache stored into persistent storage!");
}

bool cache_persist_load() {
    APP_LOG(APP_LOG_LEVEL_INFO, "Attempting to load frontable cache from persistent storage...");

    if (
        !persist_exists(PRONOUNS_KEY) ||
        !persist_exists(FRONTABLES_NUM_KEY) ||
        !persist_exists(GROUPS_NUM_KEY)
    ) {
        APP_LOG(APP_LOG_LEVEL_DEBUG, "Cannot load persistent data if it was never saved in the first place!");
        return false;
    }

    cache_clear_current_fronters();
    cache_clear_frontables();
    cache_clear_groups();

    // load pronoun map
    size_t size = sizeof(char) * MAX_CACHED_PRONOUNS * (COMPRESSED_PRONOUNS_LENGTH);
    char* pronoun_map = (char*)malloc(size);
    persist_read_data(PRONOUNS_KEY, pronoun_map, size);

    // load groups before frontables, frontables access groups
    load_groups();
    load_frontables(pronoun_map);

    free(pronoun_map);

    APP_LOG(APP_LOG_LEVEL_INFO, "Frontable cache loaded from persistent storage!");

    return true;
}

void cache_persist_delete() {
    persist_delete(PRONOUNS_KEY);
    persist_delete(FRONTABLES_NUM_KEY);
    for (uint32_t key = FRONTABLES_KEY_MIN; key <= FRONTABLES_KEY_MAX; key++) {
        persist_delete(key);
    }
    for (uint32_t key = GROUPS_KEY_MIN; key <= GROUPS_KEY_MAX; key++) {
        persist_delete(key);
    }
}

void cache_persist_print_footprint() {
    size_t pronoun_map_size = (sizeof(char) * COMPRESSED_PRONOUNS_LENGTH) * MAX_CACHED_PRONOUNS;
    size_t frontables_size = sizeof(CompressedFrontable) * MAX_CACHED_FRONTABLES;
    size_t groups_size = sizeof(CompressedGroup) * MAX_CACHED_GROUPS;
    size_t total_size = pronoun_map_size + frontables_size + groups_size;

    APP_LOG(APP_LOG_LEVEL_INFO, "PERSRISTENT CACHE FOOTPRINT:");
    APP_LOG(APP_LOG_LEVEL_INFO, "  pronoun map size: %lu b", (uint32_t)pronoun_map_size);
    APP_LOG(APP_LOG_LEVEL_INFO, "  total frontables size: %lu b", (uint32_t)frontables_size);
    APP_LOG(APP_LOG_LEVEL_INFO, "  total groups size: %lu b", (uint32_t)groups_size);
    APP_LOG(APP_LOG_LEVEL_INFO, "  TOTAL FOOTPRINT: %lu b", (uint32_t)(total_size));
}

void frontable_cache_init() {
    // create systems
    frontable_system_create(FRONTABLE_SYSTEM_MAX_FRONTABLES, &frontables);
    group_system_create(GROUP_SYSTEM_MAX_GROUPS, &groups);
    // frontable_system_create(FRONTABLE_QUEUE_SIZE, &frontable_queue);
    // group_system_create(GROUP_QUEUE_SIZE, &group_queue);

    index_list_create(&members);
    index_list_create(&custom_fronts);
    index_list_create(&current_fronters);

    current_fronter_queue = malloc(sizeof(CurrentFrontData) * CURRENT_FRONTER_QUEUE_SIZE);
    current_fronter_queue_count = 0;
}

void frontable_cache_deinit() {
    cache_clear_current_fronters();
    cache_clear_frontables();
    cache_clear_groups();

    frontable_system_destroy(&frontables);
    group_system_destroy(&groups);
    // frontable_system_destroy(&frontable_queue);
    // group_system_destroy(&group_queue);

    index_list_destroy(&members);
    index_list_destroy(&custom_fronts);
    index_list_destroy(&current_fronters);

    free(current_fronter_queue);
    current_fronter_queue = NULL;
    current_fronter_queue_count = 0;
}
