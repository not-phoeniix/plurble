#pragma once

#include "../frontables/frontable_system.h"
#include "../frontables/group_system.h"
#include <pebble.h>

struct FrontableMenu;
typedef struct FrontableMenu FrontableMenu;

typedef void (*FrontableMenuDrawRowCallback)(
    FrontableMenu* menu,
    GContext* ctx,
    const Layer* cell_layer,
    bool selected,
    Frontable f,
    Group g
);

typedef struct {
    MenuLayerSelectCallback select;
    FrontableMenuDrawRowCallback draw_row;
    WindowHandler window_load;
    WindowHandler window_unload;
} MemberMenuCallbacks;

typedef struct {
    Group g; // if not GROUP_INVALID, data will be pulled from from gs
    const char* name;
    GColor color;
    const IndexList* frontables;
} FrontableMenuGroupData;

// void frontable_menu_draw_cell_custom(
//     FrontableMenu* menu,
//     GContext* ctx,
//     const Layer* cell_layer,
//     const char* main_text,
//     const char* bottom_left_text,
//     const char* bottom_right_text,
//     GColor tag_color
// );
void frontable_menu_select(FrontableMenu* menu, MenuIndex* cell_index);
void frontable_menu_update_colors(FrontableMenu* menu, GColor background_color);
FrontableMenu* frontable_menu_create(
    MemberMenuCallbacks callbacks,
    FrontableMenuGroupData group_data
);
void frontable_menu_destroy(FrontableMenu* menu);
void frontable_menu_window_push(FrontableMenu* menu, bool recursive, bool animated);
void frontable_menu_window_remove(FrontableMenu* menu);
void frontable_menu_window_pop_to_root(FrontableMenu* menu, bool animated);
void frontable_menu_set_parent(FrontableMenu* menu, FrontableMenu* parent);
void frontable_menu_clear_children(FrontableMenu* menu);
const IndexList* frontable_menu_get_frontables(FrontableMenu* menu);
void frontable_menu_set_frontables(FrontableMenu* menu, const IndexList* frontables);
Window* frontable_menu_get_window(FrontableMenu* menu);
MenuIndex frontable_menu_get_selected_index(FrontableMenu* menu);
MenuLayer* frontable_menu_get_menu_layer(FrontableMenu* menu);
GColor frontable_menu_get_current_highlight_color(FrontableMenu* menu);
void frontable_menu_set_group_color(FrontableMenu* menu, GColor color);
void frontable_menu_set_selected_index(FrontableMenu* menu, uint16_t index);
void frontable_menu_clamp_selected_index(FrontableMenu* menu);
const char* frontable_menu_get_name(FrontableMenu* menu);
