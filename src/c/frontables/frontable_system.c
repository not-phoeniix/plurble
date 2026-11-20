#include "frontable_system.h"
#include "../tools/string_tools.h"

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

    strncpy(
        &dest_sys->f_name[f * FRONTABLE_NAME_LENGTH],
        &src_sys->f_name[src_f * FRONTABLE_NAME_LENGTH],
        FRONTABLE_NAME_LENGTH
    );
    strncpy(
        &dest_sys->f_pronouns[f * FRONTABLE_PRONOUNS_LENGTH],
        &src_sys->f_pronouns[src_f * FRONTABLE_PRONOUNS_LENGTH],
        FRONTABLE_PRONOUNS_LENGTH
    );

    dest_sys->f_hash[f] = src_sys->f_hash[src_f];
    dest_sys->f_group_bit_field[f] = src_sys->f_group_bit_field[src_f];
    dest_sys->f_time_started_fronting[f] = src_sys->f_time_started_fronting[src_f];
    dest_sys->f_packed_data[f] = src_sys->f_packed_data[src_f];

    return f;
}

void frontable_system_clear(FrontableSystem* system) {
    system->count = 0;
}

const char* frontable_get_name(const FrontableSystem* system, Frontable f) {
    return &system->f_name[f * FRONTABLE_NAME_LENGTH];
}

const char* frontable_get_pronouns(const FrontableSystem* system, Frontable f) {
    return &system->f_pronouns[f * FRONTABLE_PRONOUNS_LENGTH];
}

bool frontable_get_is_fronting(const FrontableSystem* system, Frontable f) {
    return frontable_packed_data_get_is_fronting(system->f_time_started_fronting[f]);
}

void frontable_set_is_fronting(FrontableSystem* system, Frontable f, bool fronting) {
    if (frontable_get_is_fronting(system, f) != fronting) {
        system->f_packed_data[f] ^= 0b10000000;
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
    packed_data |= (0b10000000 * fronting);
    packed_data |= (0b01000000 * is_custom);
    packed_data |= (0b00111111 & color.argb);
    return packed_data;
}

bool frontable_packed_data_get_is_custom(uint8_t packed_data) {
    return (packed_data & 0b01000000) != 0;
}

bool frontable_packed_data_get_is_fronting(uint8_t packed_data) {
    return (packed_data & 0b10000000) != 0;
}

GColor frontable_packed_data_get_color(uint8_t packed_data) {
    static const uint8_t MASK = 0b00111111;
    return (GColor) {
        .argb = ~MASK | (packed_data & MASK)
    };
}
