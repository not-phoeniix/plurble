#include "frontable_system.h"
#include "../prefs.h"
#include "../tools/string_tools.h"

#define PACKED_DATA_COLOR_MASK 0b00111111
#define PACKED_DATA_IS_FRONTING_MASK 0b10000000
#define PACKED_DATA_IS_CUSTOM_MASK 0b01000000

void frontable_system_create(uint16_t max_size, FrontableSystem* out_fs) {
    out_fs->max_size = max_size;
    out_fs->count = 0;

    out_fs->f_name = malloc(sizeof(char) * FRONTABLE_NAME_LENGTH * out_fs->max_size);
    out_fs->f_pronouns = malloc(sizeof(char) * FRONTABLE_PRONOUNS_LENGTH * out_fs->max_size);
    out_fs->f_hash = malloc(sizeof(uint32_t) * out_fs->max_size);
    out_fs->f_group_bit_field = malloc(sizeof(uint32_t) * out_fs->max_size);
    out_fs->f_time_started_fronting = malloc(sizeof(uint32_t) * out_fs->max_size);
    out_fs->f_packed_data = malloc(sizeof(uint8_t) * out_fs->max_size);
}

void frontable_system_destroy(FrontableSystem* system) {
    free(system->f_name);
    free(system->f_pronouns);
    free(system->f_hash);
    free(system->f_group_bit_field);
    free(system->f_time_started_fronting);
    free(system->f_packed_data);

    memset(system, 0, sizeof(FrontableSystem));
}

Frontable frontable_system_add_frontable(FrontableSystem* system, const FrontableData* data) {
    if (system->count >= system->max_size) {
        return FRONTABLE_INVALID;
    }

    Frontable f = system->count++;

    frontable_set_data(system, f, data);

    return f;
}

Frontable frontable_system_add_frontable_copy(
    FrontableSystem* dest_sys,
    const FrontableSystem* src_sys,
    Frontable src_f
) {
    if (dest_sys->count >= dest_sys->max_size) {
        return FRONTABLE_INVALID;
    }

    Frontable f = dest_sys->count++;

    FrontableData data = frontable_get_data(src_sys, src_f);
    frontable_set_data(dest_sys, f, &data);

    return f;
}

void frontable_system_clear(FrontableSystem* system) {
    system->count = 0;
}

FrontableData frontable_get_data(const FrontableSystem* system, Frontable f) {
    return (FrontableData) {
        .name = frontable_get_name(system, f),
        .pronouns = frontable_get_pronouns(system, f),
        .hash = system->f_hash[f],
        .group_bit_field = system->f_group_bit_field[f],
        .time_started_fronting = system->f_time_started_fronting[f],
        .packed_data = system->f_packed_data[f],
    };
}

void frontable_set_data(FrontableSystem* system, Frontable f, const FrontableData* data) {
    // copy strings
    string_safe_copy(
        &system->f_name[f * FRONTABLE_NAME_LENGTH],
        data->name,
        FRONTABLE_NAME_LENGTH
    );
    string_safe_copy(
        &system->f_pronouns[f * FRONTABLE_PRONOUNS_LENGTH],
        data->pronouns,
        FRONTABLE_PRONOUNS_LENGTH
    );

    // set individual props
    system->f_hash[f] = data->hash;
    system->f_group_bit_field[f] = data->group_bit_field;
    system->f_time_started_fronting[f] = data->time_started_fronting;
    system->f_packed_data[f] = data->packed_data;
}

const char* frontable_get_name(const FrontableSystem* system, Frontable f) {
    return &system->f_name[f * FRONTABLE_NAME_LENGTH];
}

const char* frontable_get_pronouns(const FrontableSystem* system, Frontable f) {
    return &system->f_pronouns[f * FRONTABLE_PRONOUNS_LENGTH];
}

bool frontable_get_is_fronting(const FrontableSystem* system, Frontable f) {
    return frontable_packed_data_get_is_fronting(system->f_packed_data[f]);
}

void frontable_set_is_fronting(FrontableSystem* system, Frontable f, bool fronting) {
    if (frontable_get_is_fronting(system, f) != fronting) {
        system->f_packed_data[f] ^= PACKED_DATA_IS_FRONTING_MASK;
    }
}

bool frontable_get_is_custom(const FrontableSystem* system, Frontable f) {
    return frontable_packed_data_get_is_custom(system->f_packed_data[f]);
}

GColor frontable_get_color(const FrontableSystem* system, Frontable f) {
    return frontable_packed_data_get_color(system->f_packed_data[f]);
}

uint8_t frontable_make_packed_data(bool fronting, bool is_custom, GColor color) {
    uint8_t packed_data = 0;
    packed_data |= (PACKED_DATA_IS_FRONTING_MASK * fronting);
    packed_data |= (PACKED_DATA_IS_CUSTOM_MASK * is_custom);
    packed_data |= (PACKED_DATA_COLOR_MASK & color.argb);
    return packed_data;
}

bool frontable_packed_data_get_is_custom(uint8_t packed_data) {
    return (packed_data & PACKED_DATA_IS_CUSTOM_MASK) != 0;
}

bool frontable_packed_data_get_is_fronting(uint8_t packed_data) {
    return (packed_data & PACKED_DATA_IS_FRONTING_MASK) != 0;
}

GColor frontable_packed_data_get_color(uint8_t packed_data) {
    return (GColor) {
        .argb = ~PACKED_DATA_COLOR_MASK | (packed_data & PACKED_DATA_COLOR_MASK)
    };
}

bool frontable_valid(const FrontableSystem* system, Frontable f) {
    return f != FRONTABLE_INVALID && f < system->count;
}
