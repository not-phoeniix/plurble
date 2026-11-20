#pragma once

#include <pebble.h>

/// @brief Dynamically sized list of indices used to
//         index into a type of uint16-indexed system
typedef struct {
    uint16_t* data;
    uint16_t max_size;
    uint16_t count;
} IndexList;

void index_list_create(IndexList* out_list);
void index_list_duplicate(IndexList* dest, const IndexList* src);
void index_list_destroy(IndexList* list);
void index_list_add(IndexList* list, uint16_t i);
void index_list_clear(IndexList* list);
bool index_list_contains(const IndexList* list, uint16_t i);
