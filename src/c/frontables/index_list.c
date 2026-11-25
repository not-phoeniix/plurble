#include "index_list.h"

static void double_size(IndexList* list) {
    uint16_t* old_data = list->data;
    uint16_t* new_data = malloc(sizeof(uint16_t) * list->max_size * 2);
    memcpy(new_data, old_data, sizeof(uint16_t) * list->count);

    list->data = new_data;
    list->max_size *= 2;
    free(old_data);
}

void index_list_create(IndexList* out_list) {
    out_list->count = 0;
    out_list->max_size = 4;
    out_list->data = malloc(sizeof(uint16_t) * out_list->max_size);
}

void index_list_duplicate(IndexList* dest, const IndexList* src) {
    if (dest->data != NULL) {
        free(dest->data);
    }

    dest->count = src->count;
    dest->max_size = src->max_size;
    if (dest->max_size == 0) {
        dest->max_size = 4;
    }
    dest->data = malloc(sizeof(uint16_t) * dest->max_size);
    if (src->data != NULL) {
        memcpy(dest->data, src->data, sizeof(uint16_t) * src->count);
    }
}

void index_list_destroy(IndexList* list) {
    if (list->data != NULL) {
        free(list->data);
    }
    memset(list, 0, sizeof(IndexList));
}

void index_list_add(IndexList* list, uint16_t i) {
    while (list->count >= list->max_size) {
        double_size(list);
    }

    list->data[list->count++] = i;
}

void index_list_clear(IndexList* list) {
    list->count = 0;
}

bool index_list_contains(const IndexList* list, uint16_t i) {
    bool contains = false;

    for (uint16_t j = 0; j < list->count; j++) {
        contains |= (list->data[j] == i);
    }

    return contains;
}
