#pragma once

#include <pebble.h>

typedef uint16_t Frontable;

#define FRONTABLE_INVALID UINT16_MAX
#define FRONTABLE_NAME_LENGTH 32
#define FRONTABLE_PRONOUNS_LENGTH 16
#define FRONTABLE_SYSTEM_MAX_FRONTABLES 200

typedef struct {
    char* f_name;
    char* f_pronouns;
    uint32_t* f_hash;
    uint32_t* f_group_bit_field;
    uint32_t* f_time_started_fronting;
    uint8_t* f_packed_data;

    uint16_t max_size;
    uint16_t count;
} FrontableSystem;

typedef struct {
    const char* name;
    const char* pronouns;
    uint32_t hash;
    uint32_t group_bit_field;
    uint32_t time_started_fronting;
    uint8_t packed_data;
} FrontableData;

void frontable_system_create(uint16_t max_size, FrontableSystem* out_fs);
void frontable_system_destroy(FrontableSystem* system);
Frontable frontable_system_add_frontable(FrontableSystem* system, const FrontableData* data);
Frontable frontable_system_add_frontable_copy(
    FrontableSystem* dest_sys,
    const FrontableSystem* src_sys,
    Frontable src_f
);
void frontable_system_clear(FrontableSystem* system);
FrontableData frontable_get_data(const FrontableSystem* system, Frontable f);
void frontable_set_data(FrontableSystem* system, Frontable f, const FrontableData* data);
const char* frontable_get_name(const FrontableSystem* system, Frontable f);
const char* frontable_get_pronouns(const FrontableSystem* system, Frontable f);
bool frontable_get_is_fronting(const FrontableSystem* system, Frontable f);
void frontable_set_is_fronting(FrontableSystem* system, Frontable f, bool fronting);
bool frontable_get_is_custom(const FrontableSystem* system, Frontable f);
GColor frontable_get_color(const FrontableSystem* system, Frontable f);
uint8_t frontable_make_packed_data(bool fronting, bool is_custom, GColor color);
bool frontable_packed_data_get_is_custom(uint8_t packed_data);
bool frontable_packed_data_get_is_fronting(uint8_t packed_data);
GColor frontable_packed_data_get_color(uint8_t packed_data);
